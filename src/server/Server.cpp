#include "Server.hpp"
#include "../auth/crypto.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>
#include <regex>
#include <random>
#include <filesystem>
#include <algorithm>

namespace server {

using json = nlohmann::json;

static int64_t current_timestamp() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

static void send_error(httplib::Response& res,
                       int status_code,
                       const std::string& message,
                       const std::string& field = "",
                       const std::string& code = "") {
    json j;
    j["error"] = message;
    if (!field.empty()) {
        j["field"] = field;
    }
    if (!code.empty()) {
        j["code"] = code;
    }
    res.status = status_code;
    res.set_content(j.dump(2), "application/json");
}

static void send_json(httplib::Response& res, int status_code, const json& payload) {
    res.status = status_code;
    res.set_content(payload.dump(2), "application/json");
}

static bool is_valid_email_format(const std::string& email) {
    if (email.size() < 5 || email.size() > 254) return false;
    if (email.find(' ') != std::string::npos) return false;
    
    size_t at_pos = email.find('@');
    if (at_pos == std::string::npos || at_pos == 0 || at_pos == email.size() - 1) return false;
    
    // Ensure only one @
    if (email.find('@', at_pos + 1) != std::string::npos) return false;

    size_t dot_pos = email.find('.', at_pos + 2);
    if (dot_pos == std::string::npos || dot_pos == email.size() - 1) return false;

    // Reject SQL injection characters or suspicious delimiters in email field
    for (char c : email) {
        if (c == '\'' || c == '\"' || c == ';' || c == '-' && email.find("--") != std::string::npos) {
            // Note: Even if passed to DB, prepared statements protect against it.
            // But strict format validation flags it as invalid email.
            return false;
        }
    }

    return true;
}

static std::string get_field(const httplib::Request& req, const std::string& key) {
    if (req.has_file(key)) {
        return req.get_file_value(key).content;
    }
    if (req.has_param(key)) {
        return req.get_param_value(key);
    }
    return "";
}

static std::string generate_random_filename(const std::string& prefix, const std::string& ext) {
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<uint32_t> dis;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%lld_%08x%s", prefix.c_str(), static_cast<long long>(now), dis(gen), ext.c_str());
    return std::string(buf);
}

static bool validate_image_file(const httplib::MultipartFormData& file, std::string& out_ext, std::string& err_code) {
    // Check size <= 5MB (5 * 1024 * 1024 = 5242880 bytes)
    if (file.content.size() > 5242880) {
        err_code = "FILE_TOO_LARGE";
        return false;
    }

    // Check filename extension
    std::string ext = "";
    size_t dot_pos = file.filename.find_last_of('.');
    if (dot_pos != std::string::npos) {
        ext = file.filename.substr(dot_pos);
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    }

    // Check magic bytes
    const auto& c = file.content;
    bool is_jpeg = (c.size() >= 3 &&
                    static_cast<unsigned char>(c[0]) == 0xFF &&
                    static_cast<unsigned char>(c[1]) == 0xD8 &&
                    static_cast<unsigned char>(c[2]) == 0xFF);

    bool is_png = (c.size() >= 8 &&
                   static_cast<unsigned char>(c[0]) == 0x89 &&
                   c[1] == 'P' && c[2] == 'N' && c[3] == 'G' &&
                   c[4] == '\r' && c[5] == '\n' &&
                   static_cast<unsigned char>(c[6]) == 0x1A && c[7] == '\n');

    if (is_jpeg || ext == ".jpg" || ext == ".jpeg") {
        out_ext = ".jpg";
        return true;
    } else if (is_png || ext == ".png") {
        out_ext = ".png";
        return true;
    }

    err_code = "INVALID_FILE_TYPE";
    return false;
}

Server::Server(const std::string& host,
               int port,
               const std::string& static_dir,
               int64_t session_timeout_seconds,
               db::Database& database,
               int overdue_days)
    : host_(host),
      port_(port),
      static_dir_(static_dir),
      session_timeout_seconds_(session_timeout_seconds),
      overdue_days_(overdue_days),
      db_(database) {
    
    setup_logging();
    warm_caches();
    setup_routes();
}

Server::~Server() {
    stop();
}

void Server::index_issue_ds(const db::IssueDetail& item) {
    // 1. Insert into Quadtree spatial index
    spatial_index_.insert(ds::Point(
        item.issue.latitude,
        item.issue.longitude,
        static_cast<int>(item.issue.id),
        static_cast<int>(item.issue.category_id)
    ));

    // 2. Insert into Trie autocomplete index
    char ticket_buf[32];
    std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(item.issue.id));

    ds::SuggestionItem sugg{
        static_cast<int>(item.issue.id),
        ticket_buf,
        item.issue.title,
        item.category_name
    };

    // Index full title
    search_trie_.insert(item.issue.title, sugg);
    // Index ticket number (e.g. CF-0001)
    search_trie_.insert(ticket_buf, sugg);
    // Index category name
    search_trie_.insert(item.category_name, sugg);
    // Index area name if not empty
    if (!item.issue.area_name.empty()) {
        search_trie_.insert(item.issue.area_name, sugg);
    }

    // Index individual words in title (>= 3 chars)
    std::string word;
    for (char c : item.issue.title) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            word.push_back(c);
        } else {
            if (word.size() >= 3) {
                search_trie_.insert(word, sugg);
            }
            word.clear();
        }
    }
    if (word.size() >= 3) {
        search_trie_.insert(word, sugg);
    }
}

void Server::warm_caches() {
    std::cout << "[Server] Pre-warming in-memory Data Structures from SQLite..." << std::endl;

    // 1. Warm email -> user_id Hash Table
    auto users = db_.get_all_users();
    for (const auto& u : users) {
        email_cache_.insert(u.email, u.id);
    }
    std::cout << "[Server] Cached " << users.size() << " user emails in HashTable." << std::endl;

    // 2. Warm active session tokens Hash Table
    int64_t now = current_timestamp();
    auto active_sessions = db_.get_active_sessions(now);
    for (const auto& s : active_sessions) {
        session_cache_.insert(s.token, s);
    }
    std::cout << "[Server] Cached " << active_sessions.size() << " active sessions in HashTable." << std::endl;

    // 3. Warm Quadtree and Trie with all issues
    auto issues = db_.get_all_issues_unfiltered();
    for (const auto& item : issues) {
        index_issue_ds(item);
    }
    std::cout << "[Server] Indexed " << issues.size() << " issues into Quadtree and Trie." << std::endl;
}

void Server::process_notification_queue() {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    while (!notification_queue_.empty()) {
        NotificationJob job = notification_queue_.pop();
        auto subscribers = db_.get_subscribers_for_issue(job.issue_id);

        std::string status_readable = (job.new_status == "fixed") ? "Fixed" :
                                      (job.new_status == "in_progress") ? "In Progress" : "Reported";

        std::string msg = "Status update on " + job.ticket_number + " (" + job.issue_title + "): " +
                          "changed from " + job.old_status + " to " + status_readable + ".";
        if (!job.note.empty()) {
            msg += " Note: " + job.note;
        }

        for (int64_t uid : subscribers) {
            db_.add_notification(uid, job.issue_id, msg);
        }
        std::cout << "[NotificationQueue] Delivered status update for " << job.ticket_number 
                  << " to " << subscribers.size() << " citizen subscribers." << std::endl;
    }
}

void Server::setup_logging() {
    svr_.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        char time_buf[64];
        std::tm tm_buf{};
#ifdef _WIN32
        localtime_s(&tm_buf, &now);
#else
        localtime_r(&now, &tm_buf);
#endif
        std::strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_buf);

        std::cout << "[" << time_buf << "] "
                  << req.method << " "
                  << req.path << " -> "
                  << res.status << " ("
                  << req.remote_addr << ")" << std::endl;
    });
}

std::string Server::extract_token(const httplib::Request& req) const {
    // 1. Check Authorization: Bearer <token>
    if (req.has_header("Authorization")) {
        std::string auth_header = req.get_header_value("Authorization");
        const std::string prefix = "Bearer ";
        if (auth_header.rfind(prefix, 0) == 0) {
            return auth_header.substr(prefix.length());
        }
        return auth_header;
    }

    // 2. Check X-Session-Token header
    if (req.has_header("X-Session-Token")) {
        return req.get_header_value("X-Session-Token");
    }

    // 3. Check Cookie: session_token=<token>
    if (req.has_header("Cookie")) {
        std::string cookie_header = req.get_header_value("Cookie");
        std::string key = "session_token=";
        size_t pos = cookie_header.find(key);
        if (pos != std::string::npos) {
            size_t start = pos + key.length();
            size_t end = cookie_header.find(';', start);
            if (end == std::string::npos) end = cookie_header.length();
            return cookie_header.substr(start, end - start);
        }
    }

    return "";
}

void Server::setup_routes() {
    // Mount static file directory
    svr_.set_mount_point("/", static_dir_);
    svr_.set_mount_point("/static", static_dir_);
    svr_.set_mount_point("/uploads", "public/uploads");
    svr_.set_mount_point("/uploads", "uploads");

    // Health check endpoint
    svr_.Get("/health", [this](const httplib::Request&, httplib::Response& res) {
        json j;
        j["status"] = "ok";
        j["timestamp"] = current_timestamp();
        j["issues_count"] = db_.get_issues_count();
        j["categories_count"] = db_.get_categories_count();
        j["cached_sessions"] = session_cache_.size();
        j["cached_emails"] = email_cache_.size();
        send_json(res, 200, j);
    });

    // Helper lambda for Register logic
    auto handle_register = [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            send_error(res, 400, "Invalid JSON in request body", "", "INVALID_JSON");
            return;
        }

        std::string name = body.value("name", "");
        std::string email = body.value("email", "");
        std::string password = body.value("password", "");

        if (name.empty()) {
            send_error(res, 400, "Name is required and cannot be empty", "name", "MISSING_NAME");
            return;
        }

        if (email.empty()) {
            send_error(res, 400, "Email is required and cannot be empty", "email", "MISSING_EMAIL");
            return;
        }

        if (!is_valid_email_format(email)) {
            send_error(res, 400, "Invalid email address format", "email", "INVALID_EMAIL");
            return;
        }

        if (password.length() < 6) {
            send_error(res, 400, "Password must be at least 6 characters long", "password", "PASSWORD_TOO_SHORT");
            return;
        }

        // Fast O(1) duplicate check using hand-written Hash Table
        int64_t existing_id = 0;
        if (email_cache_.find(email, existing_id) || db_.get_user_by_email(email).has_value()) {
            send_error(res, 409, "An account with this email already exists", "email", "DUPLICATE_EMAIL");
            return;
        }

        std::string salt = auth::generate_salt(16);
        std::string hash = auth::hash_password(password, salt);

        int64_t user_id = db_.create_user(name, email, hash, salt, "user");
        if (user_id <= 0) {
            send_error(res, 500, "Failed to create user record", "", "DB_ERROR");
            return;
        }

        // Cache new user email into Hash Table
        email_cache_.insert(email, user_id);

        // Generate session
        std::string token = auth::generate_session_token(32);
        int64_t expires_at = current_timestamp() + session_timeout_seconds_;
        db_.create_session(token, user_id, expires_at);

        // Cache session into hand-written Hash Table
        db::Session session_record{token, user_id, current_timestamp(), expires_at};
        session_cache_.insert(token, session_record);

        json resp;
        resp["message"] = "User registered successfully";
        resp["user"] = {
            {"id", user_id},
            {"name", name},
            {"email", email},
            {"role", "user"}
        };
        resp["session_token"] = token;
        resp["expires_at"] = expires_at;

        send_json(res, 201, resp);
    };

    svr_.Post("/api/register", handle_register);
    svr_.Post("/register", handle_register);
    svr_.Post("/api/auth/register", handle_register);

    // Helper lambda for Login logic
    auto handle_login = [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            send_error(res, 400, "Invalid JSON in request body", "", "INVALID_JSON");
            return;
        }

        std::string email = body.value("email", "");
        std::string password = body.value("password", "");

        if (email.empty() || password.empty()) {
            send_error(res, 400, "Both email and password are required", "", "MISSING_CREDENTIALS");
            return;
        }

        // Retrieve user securely using parameterized SQLite statement (safe against SQL injection)
        auto user_opt = db_.get_user_by_email(email);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Invalid email or password", "", "INVALID_CREDENTIALS");
            return;
        }

        const auto& user = user_opt.value();
        if (!auth::verify_password(password, user.salt, user.password_hash)) {
            send_error(res, 401, "Invalid email or password", "", "INVALID_CREDENTIALS");
            return;
        }

        // Create new session
        std::string token = auth::generate_session_token(32);
        int64_t expires_at = current_timestamp() + session_timeout_seconds_;
        db_.create_session(token, user.id, expires_at);

        // Store session in hand-written Hash Table
        db::Session session_record{token, user.id, current_timestamp(), expires_at};
        session_cache_.insert(token, session_record);

        json resp;
        resp["message"] = "Login successful";
        resp["user"] = {
            {"id", user.id},
            {"name", user.name},
            {"email", user.email},
            {"role", user.role}
        };
        resp["session_token"] = token;
        resp["expires_at"] = expires_at;

        send_json(res, 200, resp);
    };

    svr_.Post("/api/login", handle_login);
    svr_.Post("/login", handle_login);
    svr_.Post("/api/auth/login", handle_login);

    // Helper lambda for Logout logic
    auto handle_logout = [this](const httplib::Request& req, httplib::Response& res) {
        std::string token = extract_token(req);
        if (token.empty()) {
            send_error(res, 400, "No active session token provided to logout", "", "MISSING_TOKEN");
            return;
        }

        // O(1) removal from hand-written Hash Table
        session_cache_.remove(token);

        // Remove from database
        db_.delete_session(token);

        json resp;
        resp["message"] = "Logged out successfully";
        send_json(res, 200, resp);
    };

    svr_.Post("/api/logout", handle_logout);
    svr_.Post("/logout", handle_logout);
    svr_.Post("/api/auth/logout", handle_logout);

    // Helper lambda for Me profile logic
    auto handle_me = [this](const httplib::Request& req, httplib::Response& res) {
        std::string token = extract_token(req);
        if (token.empty()) {
            send_error(res, 401, "Authentication required. Missing authorization token.", "", "UNAUTHORIZED");
            return;
        }

        // 1. Fast O(1) session lookup in hand-written Hash Table
        db::Session session;
        bool found_in_cache = session_cache_.find(token, session);

        // 2. If not found in cache, check SQLite
        if (!found_in_cache) {
            auto db_session = db_.get_session(token);
            if (!db_session.has_value()) {
                send_error(res, 401, "Invalid or expired session token", "", "INVALID_SESSION");
                return;
            }
            session = db_session.value();
            session_cache_.insert(token, session);
        }

        // 3. Verify session expiration
        int64_t now = current_timestamp();
        if (session.expires_at <= now) {
            // Remove expired session from cache and DB
            session_cache_.remove(token);
            db_.delete_session(token);
            send_error(res, 401, "Session has expired. Please log in again.", "", "SESSION_EXPIRED");
            return;
        }

        // 4. Fetch user details
        auto user_opt = db_.get_user_by_id(session.user_id);
        if (!user_opt.has_value()) {
            send_error(res, 404, "User account no longer exists", "", "USER_NOT_FOUND");
            return;
        }

        const auto& user = user_opt.value();
        json resp;
        resp["user"] = {
            {"id", user.id},
            {"name", user.name},
            {"email", user.email},
            {"role", user.role},
            {"created_at", user.created_at}
        };
        resp["session"] = {
            {"expires_at", session.expires_at},
            {"time_remaining_seconds", session.expires_at - now}
        };

        send_json(res, 200, resp);
    };

    svr_.Get("/api/me", handle_me);
    svr_.Get("/me", handle_me);
    svr_.Get("/api/auth/me", handle_me);

    // Developer / Testing route to force session expiration
    svr_.Post("/api/test/expire-session", [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            send_error(res, 400, "Invalid JSON in request body", "", "INVALID_JSON");
            return;
        }

        std::string token = body.value("token", "");
        if (token.empty()) {
            send_error(res, 400, "Token field is required", "token", "MISSING_TOKEN");
            return;
        }

        int64_t past_timestamp = current_timestamp() - 3600; // 1 hour in the past
        db_.update_session_expiry(token, past_timestamp);

        // Update in hash table as well
        db::Session s;
        if (session_cache_.find(token, s)) {
            s.expires_at = past_timestamp;
            session_cache_.insert(token, s);
        }

        json resp;
        resp["message"] = "Session expiration updated to the past successfully";
        resp["token"] = token;
        resp["new_expires_at"] = past_timestamp;
        send_json(res, 200, resp);
    });

    // Helper for formatting issues as JSON
    auto format_issue = [this](const db::IssueDetail& item) -> json {
        char ticket_buf[32];
        std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(item.issue.id));

        int64_t now_ts = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        bool is_overdue = (item.issue.status != "fixed") &&
                          ((now_ts - item.issue.created_at) > (static_cast<int64_t>(overdue_days_) * 86400));

        json j;
        j["id"] = item.issue.id;
        j["ticket_number"] = ticket_buf;
        j["title"] = item.issue.title;
        j["description"] = item.issue.description;
        j["category_id"] = item.issue.category_id;
        j["category_name"] = item.category_name;
        j["icon_key"] = item.category_icon;
        j["latitude"] = item.issue.latitude;
        j["longitude"] = item.issue.longitude;
        j["address_text"] = item.issue.address_text;
        j["area_name"] = item.issue.area_name;
        j["status"] = item.issue.status;
        j["is_overdue"] = is_overdue;
        j["overdue_days_limit"] = overdue_days_;
        j["upvote_count"] = item.issue.upvote_count;
        j["flag_count"] = item.issue.flag_count;
        j["created_at"] = item.issue.created_at;
        j["updated_at"] = item.issue.updated_at;
        j["fixed_at"] = item.issue.fixed_at;
        j["user_id"] = item.issue.user_id;
        j["user_name"] = item.user_name;
        j["latest_note"] = item.latest_note;

        json imgs = json::array();
        for (const auto& im : item.images) {
            imgs.push_back({
                {"id", im.id},
                {"kind", im.kind},
                {"file_path", im.file_path},
                {"thumb_path", im.thumb_path}
            });
        }
        j["images"] = imgs;
        return j;
    };

    // GET /api/issues (filters: status, category, search, sort, page)
    // Uses hand-written ds::merge_sort for stable O(n log n) sorting
    svr_.Get("/api/issues", [this, format_issue](const httplib::Request& req, httplib::Response& res) {
        std::string status = req.get_param_value("status");
        std::string cat_str = req.get_param_value("category");
        int64_t cat_id = 0;
        if (!cat_str.empty()) {
            try { cat_id = std::stoll(cat_str); } catch (...) {}
        }
        std::string search = req.get_param_value("search");
        std::string sort = req.get_param_value("sort");
        if (sort.empty()) sort = "newest";

        int page = 1;
        std::string page_str = req.get_param_value("page");
        if (!page_str.empty()) {
            try { page = std::stoi(page_str); } catch (...) {}
        }
        int limit = 10;
        std::string limit_str = req.get_param_value("limit");
        if (!limit_str.empty()) {
            try { limit = std::stoi(limit_str); } catch (...) {}
        }
        if (limit < 1) limit = 10;
        if (page < 1) page = 1;

        bool filter_overdue = false;
        if (req.has_param("overdue")) {
            std::string ov = req.get_param_value("overdue");
            filter_overdue = (ov == "1" || ov == "true" || ov == "yes");
        }

        // Fetch candidate issues matching filters
        auto all_issues = db_.get_all_issues_unfiltered();
        std::vector<db::IssueDetail> filtered;
        filtered.reserve(all_issues.size());

        std::string search_lower = search;
        std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);

        for (const auto& item : all_issues) {
            if (!status.empty() && status != "all" && item.issue.status != status) {
                continue;
            }
            if (cat_id > 0 && item.issue.category_id != cat_id) {
                continue;
            }
            if (filter_overdue) {
                int64_t now_ts = std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                if (item.issue.status == "fixed" || (now_ts - item.issue.created_at) <= (static_cast<int64_t>(overdue_days_) * 86400)) {
                    continue;
                }
            }
            if (!search_lower.empty()) {
                std::string t_lower = item.issue.title;
                std::transform(t_lower.begin(), t_lower.end(), t_lower.begin(), ::tolower);
                std::string d_lower = item.issue.description;
                std::transform(d_lower.begin(), d_lower.end(), d_lower.begin(), ::tolower);
                std::string a_lower = item.issue.area_name;
                std::transform(a_lower.begin(), a_lower.end(), a_lower.begin(), ::tolower);

                char ticket_buf[32];
                std::snprintf(ticket_buf, sizeof(ticket_buf), "cf-%04lld", static_cast<long long>(item.issue.id));

                if (t_lower.find(search_lower) == std::string::npos &&
                    d_lower.find(search_lower) == std::string::npos &&
                    a_lower.find(search_lower) == std::string::npos &&
                    std::string(ticket_buf).find(search_lower) == std::string::npos) {
                    continue;
                }
            }
            filtered.push_back(item);
        }

        int64_t total = static_cast<int64_t>(filtered.size());

        // Sort using hand-written ds::merge_sort (stable O(n log n))
        if (sort == "oldest") {
            ds::merge_sort(filtered, [](const db::IssueDetail& a, const db::IssueDetail& b) {
                return a.issue.created_at < b.issue.created_at;
            });
        } else if (sort == "most_upvoted") {
            ds::merge_sort(filtered, [](const db::IssueDetail& a, const db::IssueDetail& b) {
                if (a.issue.upvote_count != b.issue.upvote_count) {
                    return a.issue.upvote_count > b.issue.upvote_count;
                }
                return a.issue.created_at > b.issue.created_at;
            });
        } else if (sort == "priority") {
            int64_t now_ts = current_timestamp();
            ds::merge_sort(filtered, [now_ts](const db::IssueDetail& a, const db::IssueDetail& b) {
                double score_a = (a.issue.upvote_count * 2.0) + ((now_ts - a.issue.created_at) / 86400.0);
                double score_b = (b.issue.upvote_count * 2.0) + ((now_ts - b.issue.created_at) / 86400.0);
                return score_a > score_b;
            });
        } else {
            // Default: "newest"
            ds::merge_sort(filtered, [](const db::IssueDetail& a, const db::IssueDetail& b) {
                return a.issue.created_at > b.issue.created_at;
            });
        }

        // Pagination slice
        std::size_t offset = static_cast<std::size_t>((page - 1) * limit);
        json arr = json::array();
        for (std::size_t i = offset; i < filtered.size() && i < offset + limit; ++i) {
            arr.push_back(format_issue(filtered[i]));
        }

        json resp;
        resp["issues"] = arr;
        resp["total"] = total;
        resp["page"] = page;
        resp["limit"] = limit;
        resp["total_pages"] = (total > 0 && limit > 0) ? ((total + limit - 1) / limit) : 1;
        send_json(res, 200, resp);
    });

    // GET /api/stats/public (totals, fix rate, average days to fix, area scoreboard, issues per week)
    svr_.Get("/api/stats/public", [this](const httplib::Request&, httplib::Response& res) {
        auto stats = db_.get_public_stats();
        json resp;
        resp["total_reported"] = stats.total_reported;
        resp["total_fixed"] = stats.total_fixed;
        resp["total_in_progress"] = stats.total_in_progress;
        resp["total_open"] = stats.total_open;
        resp["total_overdue"] = db_.get_overdue_issues_count(overdue_days_);
        resp["overdue_days"] = overdue_days_;
        resp["fix_rate_percent"] = stats.fix_rate_percent;
        resp["avg_days_to_fix"] = stats.avg_days_to_fix;
        resp["area_scoreboard"] = db_.get_area_scoreboard();
        resp["issues_per_category"] = db_.get_category_breakdown();
        resp["category_breakdown"] = db_.get_category_breakdown();
        resp["issues_per_week"] = db_.get_issues_per_week();
        send_json(res, 200, resp);
    });

    // GET /api/issues/recently-fixed (with before and after photos)
    svr_.Get("/api/issues/recently-fixed", [this, format_issue](const httplib::Request& req, httplib::Response& res) {
        int limit = 6;
        std::string limit_str = req.get_param_value("limit");
        if (!limit_str.empty()) {
            try { limit = std::stoi(limit_str); } catch (...) {}
        }
        auto items = db_.get_recently_fixed(limit);
        json arr = json::array();
        for (const auto& item : items) {
            arr.push_back(format_issue(item));
        }
        send_json(res, 200, arr);
    });

    // GET /api/issues/top (limit=10)
    // Uses hand-written ds::MaxHeap: build_heap in O(n), then extract top k in O(k log n)
    svr_.Get("/api/issues/top", [this, format_issue](const httplib::Request& req, httplib::Response& res) {
        int limit = 10;
        std::string limit_str = req.get_param_value("limit");
        if (!limit_str.empty()) {
            try { limit = std::stoi(limit_str); } catch (...) {}
        }
        if (limit <= 0) limit = 10;

        int64_t now = current_timestamp();
        auto all_issues = db_.get_all_issues_unfiltered();

        struct HeapItem {
            db::IssueDetail detail;
            double score{0.0};

            // Custom comparator for Max-Heap (greater score has higher priority)
            bool operator<(const HeapItem& other) const {
                return score < other.score;
            }
        };

        std::vector<HeapItem> open_items;
        open_items.reserve(all_issues.size());

        for (const auto& item : all_issues) {
            // Omit fixed issues as specified in the master brief
            if (item.issue.status == "fixed") continue;

            double days_open = static_cast<double>(now - item.issue.created_at) / 86400.0;
            if (days_open < 0.0) days_open = 0.0;
            double score = (item.issue.upvote_count * 2.0) + days_open;

            open_items.push_back({item, score});
        }

        // Build Max-Heap using Floyd's algorithm O(n)
        ds::MaxHeap<HeapItem> max_heap;
        max_heap.load(std::move(open_items));

        // Extract top k items in O(k log n)
        auto top_items = max_heap.extract_top_k(static_cast<std::size_t>(limit));

        json arr = json::array();
        for (const auto& it : top_items) {
            arr.push_back(format_issue(it.detail));
        }
        send_json(res, 200, arr);
    });

    // GET /api/categories
    svr_.Get("/api/categories", [this](const httplib::Request&, httplib::Response& res) {
        auto cats = db_.get_all_categories();
        json arr = json::array();
        for (const auto& c : cats) {
            arr.push_back({
                {"id", c.id},
                {"name", c.name},
                {"icon_key", c.icon_key}
            });
        }
        send_json(res, 200, arr);
    });

    // =========================================================================
    // PHASE D: ADVANCED DATA STRUCTURE POWERED ENDPOINTS
    // =========================================================================

    // GET /api/issues/nearby?lat&lng&category
    // Hand-written 2D Quadtree Haversine Proximity Query (radius 100 meters)
    svr_.Get("/api/issues/nearby", [this](const httplib::Request& req, httplib::Response& res) {
        std::string lat_str = req.get_param_value("lat");
        std::string lng_str = req.get_param_value("lng");
        std::string cat_str = req.get_param_value("category");

        if (lat_str.empty() || lng_str.empty()) {
            send_error(res, 400, "Latitude and longitude query parameters are required.", "coordinates", "MISSING_COORDINATES");
            return;
        }

        double lat = 0.0;
        double lng = 0.0;
        try {
            lat = std::stod(lat_str);
            lng = std::stod(lng_str);
        } catch (...) {
            send_error(res, 400, "Coordinates must be valid numbers.", "coordinates", "INVALID_COORDINATES");
            return;
        }

        if (lat < -90.0 || lat > 90.0 || lng < -180.0 || lng > 180.0) {
            send_error(res, 400, "Invalid coordinates range.", "coordinates", "INVALID_COORDINATES");
            return;
        }

        if (cat_str.empty()) {
            send_error(res, 400, "Category parameter is required.", "category", "MISSING_CATEGORY");
            return;
        }

        int64_t category_id = 0;
        try {
            category_id = std::stoll(cat_str);
        } catch (...) {
            send_error(res, 400, "Invalid category identifier.", "category", "INVALID_CATEGORY");
            return;
        }

        // Hand-written 2D Quadtree Haversine Proximity Query (radius 100 meters)
        auto nearby_points = spatial_index_.query_radius_haversine(lat, lng, 100.0, static_cast<int>(category_id));

        json arr = json::array();
        for (const auto& pt : nearby_points) {
            auto issue_opt = db_.get_issue_by_id(pt.id);
            if (!issue_opt.has_value()) continue;
            const auto& item = issue_opt.value();

            char ticket_buf[32];
            std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(item.issue.id));

            double dist = ds::haversine_distance_meters(lat, lng, item.issue.latitude, item.issue.longitude);

            json j;
            j["id"] = item.issue.id;
            j["ticket_number"] = ticket_buf;
            j["title"] = item.issue.title;
            j["description"] = item.issue.description;
            j["category_id"] = item.issue.category_id;
            j["latitude"] = item.issue.latitude;
            j["longitude"] = item.issue.longitude;
            j["address_text"] = item.issue.address_text;
            j["area_name"] = item.issue.area_name;
            j["status"] = item.issue.status;
            j["upvote_count"] = item.issue.upvote_count;
            j["distance_meters"] = std::round(dist * 10.0) / 10.0;
            j["created_at"] = item.issue.created_at;
            arr.push_back(j);
        }

        json resp;
        resp["has_nearby"] = !arr.empty();
        resp["count"] = arr.size();
        resp["issues"] = arr;
        send_json(res, 200, resp);
    });

    // GET /api/issues/map?minLat&maxLat&minLng&maxLng&category&status
    // Uses hand-written 2D Quadtree range query for instant viewport spatial filtering
    svr_.Get("/api/issues/map", [this](const httplib::Request& req, httplib::Response& res) {
        double min_lat = -90.0, max_lat = 90.0;
        double min_lng = -180.0, max_lng = 180.0;

        if (req.has_param("minLat")) {
            try { min_lat = std::stod(req.get_param_value("minLat")); } catch (...) {}
        }
        if (req.has_param("maxLat")) {
            try { max_lat = std::stod(req.get_param_value("maxLat")); } catch (...) {}
        }
        if (req.has_param("minLng")) {
            try { min_lng = std::stod(req.get_param_value("minLng")); } catch (...) {}
        }
        if (req.has_param("maxLng")) {
            try { max_lng = std::stod(req.get_param_value("maxLng")); } catch (...) {}
        }

        int64_t cat_id = 0;
        if (req.has_param("category")) {
            try { cat_id = std::stoll(req.get_param_value("category")); } catch (...) {}
        }
        std::string status = req.get_param_value("status");

        // Quadtree range query
        ds::BoundingBox box(min_lat, max_lat, min_lng, max_lng);
        auto points = spatial_index_.query_range(box);

        json arr = json::array();
        for (const auto& pt : points) {
            if (cat_id > 0 && pt.category_id != cat_id) {
                continue;
            }

            auto issue_opt = db_.get_issue_by_id(pt.id);
            if (!issue_opt.has_value()) continue;
            const auto& item = issue_opt.value();

            if (!status.empty() && status != "all" && item.issue.status != status) {
                continue;
            }

            char ticket_buf[32];
            std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(item.issue.id));

            std::string thumb = "";
            for (const auto& img : item.images) {
                if (!img.thumb_path.empty()) {
                    thumb = img.thumb_path;
                    break;
                } else if (!img.file_path.empty()) {
                    thumb = img.file_path;
                    break;
                }
            }

            json pin;
            pin["id"] = item.issue.id;
            pin["ticket_number"] = ticket_buf;
            pin["title"] = item.issue.title;
            pin["category_id"] = item.issue.category_id;
            pin["category_name"] = item.category_name;
            pin["icon_key"] = item.category_icon;
            pin["status"] = item.issue.status;
            pin["latitude"] = item.issue.latitude;
            pin["longitude"] = item.issue.longitude;
            pin["thumb_path"] = thumb;
            pin["upvote_count"] = item.issue.upvote_count;
            pin["area_name"] = item.issue.area_name;

            arr.push_back(pin);
        }

        json resp;
        resp["count"] = arr.size();
        resp["issues"] = arr;
        send_json(res, 200, resp);
    });

    // GET /api/search/suggest?q= (Hand-written Trie prefix autocomplete, up to 8 suggestions)
    svr_.Get("/api/search/suggest", [this](const httplib::Request& req, httplib::Response& res) {
        std::string q = req.get_param_value("q");
        if (q.empty() || q.size() < 2) {
            json empty_resp;
            empty_resp["query"] = q;
            empty_resp["suggestions"] = json::array();
            send_json(res, 200, empty_resp);
            return;
        }

        // Query Trie autocomplete with BFS traversal
        auto suggs = search_trie_.get_suggestions(q, 8);

        json arr = json::array();
        for (const auto& s : suggs) {
            arr.push_back({
                {"id", s.id},
                {"ticket_number", s.ticket},
                {"title", s.text},
                {"category", s.category}
            });
        }

        json resp;
        resp["query"] = q;
        resp["count"] = arr.size();
        resp["suggestions"] = arr;
        send_json(res, 200, resp);
    });

    // POST /api/issues (multipart: fields + photo + thumbnail). Login required.
    svr_.Post("/api/issues", [this](const httplib::Request& req, httplib::Response& res) {
        // 1. Verify authentication
        std::string token = extract_token(req);
        if (token.empty()) {
            send_error(res, 401, "Authentication required. Please sign in to report a problem.", "token", "UNAUTHORIZED");
            return;
        }

        db::Session session;
        bool found = session_cache_.find(token, session);
        if (!found) {
            auto db_session = db_.get_session(token);
            if (!db_session.has_value()) {
                send_error(res, 401, "Session has expired or is invalid. Please sign in again.", "token", "SESSION_EXPIRED");
                return;
            }
            session = db_session.value();
            session_cache_.insert(token, session);
        }

        int64_t now = current_timestamp();
        if (session.expires_at < now) {
            session_cache_.remove(token);
            db_.delete_session(token);
            send_error(res, 401, "Session has expired. Please sign in again.", "token", "SESSION_EXPIRED");
            return;
        }
        int64_t user_id = session.user_id;

        // 2. Validate fields
        std::string category_str = get_field(req, "category_id");
        if (category_str.empty()) {
            send_error(res, 400, "Please select a category for this problem.", "category_id", "MISSING_CATEGORY");
            return;
        }
        int64_t category_id = 0;
        try {
            category_id = std::stoll(category_str);
        } catch (...) {
            send_error(res, 400, "Invalid category identifier.", "category_id", "INVALID_CATEGORY");
            return;
        }
        if (category_id < 1 || category_id > 8) {
            send_error(res, 400, "Selected category does not exist.", "category_id", "INVALID_CATEGORY");
            return;
        }

        std::string title = get_field(req, "title");
        // Trim leading and trailing whitespace
        while (!title.empty() && (title.front() == ' ' || title.front() == '\t' || title.front() == '\r' || title.front() == '\n')) title.erase(title.begin());
        while (!title.empty() && (title.back() == ' ' || title.back() == '\t' || title.back() == '\r' || title.back() == '\n')) title.pop_back();

        if (title.empty()) {
            send_error(res, 400, "Title is required and cannot be empty.", "title", "MISSING_TITLE");
            return;
        }
        if (title.length() < 3) {
            send_error(res, 400, "Title must be at least 3 characters long.", "title", "TITLE_TOO_SHORT");
            return;
        }
        if (title.length() > 150) {
            send_error(res, 400, "Title cannot exceed 150 characters.", "title", "TITLE_TOO_LONG");
            return;
        }

        std::string description = get_field(req, "description");
        while (!description.empty() && (description.front() == ' ' || description.front() == '\t' || description.front() == '\r' || description.front() == '\n')) description.erase(description.begin());
        while (!description.empty() && (description.back() == ' ' || description.back() == '\t' || description.back() == '\r' || description.back() == '\n')) description.pop_back();

        if (description.empty()) {
            send_error(res, 400, "Description is required and cannot be empty.", "description", "MISSING_DESCRIPTION");
            return;
        }

        std::string lat_str = get_field(req, "latitude");
        std::string lng_str = get_field(req, "longitude");
        if (lat_str.empty() || lng_str.empty()) {
            send_error(res, 400, "Geographic coordinates (latitude and longitude) are required.", "coordinates", "MISSING_COORDINATES");
            return;
        }

        double lat = 0.0;
        double lng = 0.0;
        try {
            lat = std::stod(lat_str);
            lng = std::stod(lng_str);
        } catch (...) {
            send_error(res, 400, "Coordinates must be valid decimal numbers.", "coordinates", "INVALID_COORDINATES");
            return;
        }

        if (lat < -90.0 || lat > 90.0 || lng < -180.0 || lng > 180.0) {
            send_error(res, 400, "Invalid coordinates range. Latitude must be -90 to 90, longitude -180 to 180.", "coordinates", "INVALID_COORDINATES");
            return;
        }

        std::string address_text = get_field(req, "address_text");
        std::string area_name = get_field(req, "area_name");
        if (area_name.empty()) {
            area_name = "Neighborhood Area";
        }
        if (address_text.empty()) {
            address_text = area_name;
        }

        // 3. Validate Photo
        if (!req.has_file("photo")) {
            send_error(res, 400, "A photo of the problem is required.", "photo", "MISSING_PHOTO");
            return;
        }
        auto photo_file = req.get_file_value("photo");
        if (photo_file.content.empty()) {
            send_error(res, 400, "Photo content cannot be empty.", "photo", "EMPTY_PHOTO");
            return;
        }

        std::string photo_ext;
        std::string err_code;
        if (!validate_image_file(photo_file, photo_ext, err_code)) {
            if (err_code == "FILE_TOO_LARGE") {
                send_error(res, 400, "Photo file exceeds maximum allowed size of 5 MB.", "photo", "FILE_TOO_LARGE");
            } else {
                send_error(res, 400, "Invalid photo type. Only JPG and PNG images are allowed.", "photo", "INVALID_FILE_TYPE");
            }
            return;
        }

        // 4. Save Photo and Thumbnail to disk
        std::string uploads_dir = "public/uploads";
        std::error_code ec;
        std::filesystem::create_directories(uploads_dir, ec);
        std::filesystem::create_directories("uploads", ec);

        std::string photo_filename = generate_random_filename("issue", photo_ext);
        std::string photo_path = uploads_dir + "/" + photo_filename;
        std::string uploads_mirror_path = "uploads/" + photo_filename;

        {
            std::ofstream out_file(photo_path, std::ios::binary);
            if (!out_file) {
                send_error(res, 500, "Failed to write photo to disk.", "photo", "FILE_WRITE_ERROR");
                return;
            }
            out_file.write(photo_file.content.data(), photo_file.content.size());
        }
        {
            std::ofstream mirror_file(uploads_mirror_path, std::ios::binary);
            if (mirror_file) {
                mirror_file.write(photo_file.content.data(), photo_file.content.size());
            }
        }

        std::string thumb_filename = photo_filename;
        if (req.has_file("thumb")) {
            auto thumb_file = req.get_file_value("thumb");
            if (!thumb_file.content.empty()) {
                std::string thumb_ext;
                std::string thumb_err;
                if (validate_image_file(thumb_file, thumb_ext, thumb_err)) {
                    thumb_filename = generate_random_filename("thumb", thumb_ext);
                    std::string thumb_path = uploads_dir + "/" + thumb_filename;
                    std::string thumb_mirror = "uploads/" + thumb_filename;
                    std::ofstream out_thumb(thumb_path, std::ios::binary);
                    if (out_thumb) {
                        out_thumb.write(thumb_file.content.data(), thumb_file.content.size());
                    }
                    std::ofstream out_thumb_m(thumb_mirror, std::ios::binary);
                    if (out_thumb_m) {
                        out_thumb_m.write(thumb_file.content.data(), thumb_file.content.size());
                    }
                }
            }
        }

        std::string web_photo_path = "/uploads/" + photo_filename;
        std::string web_thumb_path = "/uploads/" + thumb_filename;

        // 5. Save to database
        int64_t issue_id = db_.create_issue(user_id, title, description, category_id, lat, lng, address_text, area_name);
        if (issue_id <= 0) {
            send_error(res, 500, "Database error while saving the report.", "", "DB_ERROR");
            return;
        }

        db_.add_issue_image(issue_id, web_photo_path, web_thumb_path, "report");

        // Keep in-memory data structures (Quadtree and Trie) in sync dynamically
        auto new_issue_opt = db_.get_issue_by_id(issue_id);
        if (new_issue_opt.has_value()) {
            index_issue_ds(new_issue_opt.value());
        }

        // Format ticket number (CF-0001 style)
        char ticket_buf[32];
        std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(issue_id));

        json resp;
        resp["message"] = "Issue reported successfully";
        resp["ticket_number"] = ticket_buf;
        resp["id"] = issue_id;
        resp["title"] = title;
        resp["status"] = "reported";
        resp["created_at"] = now;

        send_json(res, 201, resp);
    });

    // Helper lambda for authenticating user on protected routes
    auto get_authenticated_user = [this](const httplib::Request& req) -> std::optional<db::User> {
        std::string token = extract_token(req);
        if (token.empty()) return std::nullopt;

        db::Session session;
        bool found = session_cache_.find(token, session);
        if (!found) {
            auto db_session = db_.get_session(token);
            if (!db_session.has_value()) return std::nullopt;
            session = db_session.value();
            session_cache_.insert(token, session);
        }
        int64_t now = current_timestamp();
        if (session.expires_at <= now) return std::nullopt;
        return db_.get_user_by_id(session.user_id);
    };

    // =========================================================================
    // PHASE E: SOCIAL, COMMENTS, UPVOTES, STATUS UPDATES & NOTIFICATIONS
    // =========================================================================

    // Handler for GET /api/issues/:id (images, status history, comments, user upvoted/flagged)
    auto handle_get_issue_detail = [this, format_issue, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        json j = format_issue(*issue_opt);

        // Fetch comments
        auto comments = db_.get_issue_comments(id);
        json comments_arr = json::array();
        for (const auto& c : comments) {
            comments_arr.push_back({
                {"id", c.id},
                {"issue_id", c.issue_id},
                {"user_id", c.user_id},
                {"user_name", c.user_name},
                {"text", c.text},
                {"created_at", c.created_at}
            });
        }
        j["comments"] = comments_arr;

        // Fetch status history
        auto history = db_.get_status_history(id);
        json history_arr = json::array();
        for (const auto& su : history) {
            history_arr.push_back({
                {"id", su.id},
                {"issue_id", su.issue_id},
                {"admin_id", su.admin_id},
                {"admin_name", su.admin_name},
                {"old_status", su.old_status},
                {"new_status", su.new_status},
                {"note", su.note},
                {"created_at", su.created_at}
            });
        }
        j["status_history"] = history_arr;

        // Check user social interactions
        auto user_opt = get_authenticated_user(req);
        bool has_upvoted = false;
        bool has_flagged = false;
        if (user_opt.has_value()) {
            has_upvoted = db_.has_user_upvoted(user_opt->id, id);
            has_flagged = db_.has_user_flagged(user_opt->id, id);
        }
        j["user_has_upvoted"] = has_upvoted;
        j["user_has_flagged"] = has_flagged;

        send_json(res, 200, j);
    };

    svr_.Get(R"(/api/issues/(?:CF-)?(\d+))", [handle_get_issue_detail](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_get_issue_detail(id, req, res);
    });

    // POST /api/issues/:id/upvote (toggle, 1 vote per user, atomic transaction)
    auto handle_upvote = [this, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in to upvote.", "token", "UNAUTHORIZED");
            return;
        }

        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        bool out_upvoted = false;
        int64_t out_new_count = 0;
        if (!db_.toggle_upvote(user_opt->id, id, out_upvoted, out_new_count)) {
            send_error(res, 500, "Failed to update upvote on issue.", "", "DB_ERROR");
            return;
        }

        char ticket_buf[32];
        std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(id));

        json resp;
        resp["id"] = id;
        resp["ticket_number"] = ticket_buf;
        resp["upvoted"] = out_upvoted;
        resp["upvote_count"] = out_new_count;
        resp["message"] = out_upvoted ? "Upvote recorded" : "Upvote removed";
        send_json(res, 200, resp);
    };

    svr_.Post(R"(/api/issues/(?:CF-)?(\d+)/upvote)", [handle_upvote](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_upvote(id, req, res);
    });

    // POST /api/issues/:id/flag (1 flag per user)
    auto handle_flag = [this, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in to flag this report.", "token", "UNAUTHORIZED");
            return;
        }

        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        int64_t out_new_count = 0;
        if (!db_.flag_issue(user_opt->id, id, out_new_count)) {
            send_error(res, 400, "You have already flagged this report for review.", "flag", "ALREADY_FLAGGED");
            return;
        }

        json resp;
        resp["id"] = id;
        resp["flagged"] = true;
        resp["flag_count"] = out_new_count;
        resp["message"] = "Report flagged for administrative review";
        send_json(res, 200, resp);
    };

    svr_.Post(R"(/api/issues/(?:CF-)?(\d+)/flag)", [handle_flag](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_flag(id, req, res);
    });

    // POST /api/issues/:id/comments (length limit + simple rate limit)
    auto handle_comment = [this, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in to comment.", "token", "UNAUTHORIZED");
            return;
        }

        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        std::string comment_text;
        try {
            if (!req.body.empty() && req.body.front() == '{') {
                json body = json::parse(req.body);
                comment_text = body.value("comment", "");
                if (comment_text.empty()) comment_text = body.value("text", "");
            }
        } catch (...) {}

        if (comment_text.empty() && req.has_param("comment")) {
            comment_text = req.get_param_value("comment");
        }

        // Trim whitespace
        while (!comment_text.empty() && (comment_text.front() == ' ' || comment_text.front() == '\t' || comment_text.front() == '\r' || comment_text.front() == '\n')) comment_text.erase(comment_text.begin());
        while (!comment_text.empty() && (comment_text.back() == ' ' || comment_text.back() == '\t' || comment_text.back() == '\r' || comment_text.back() == '\n')) comment_text.pop_back();

        if (comment_text.empty()) {
            send_error(res, 400, "Comment text cannot be empty.", "comment", "MISSING_COMMENT");
            return;
        }

        if (comment_text.length() > 500) {
            send_error(res, 400, "Comment cannot exceed 500 characters.", "comment", "COMMENT_TOO_LONG");
            return;
        }

        // Rate limit: 15 seconds
        int64_t now = current_timestamp();
        int64_t last_time = db_.get_last_comment_time(user_opt->id);
        if (now - last_time < 15) {
            send_error(res, 429, "Please wait a few seconds before posting another comment.", "comment", "RATE_LIMITED");
            return;
        }

        int64_t comment_id = db_.add_comment(user_opt->id, id, comment_text);
        if (comment_id <= 0) {
            send_error(res, 500, "Failed to save comment.", "", "DB_ERROR");
            return;
        }

        json resp;
        resp["message"] = "Comment posted successfully";
        resp["comment"] = {
            {"id", comment_id},
            {"issue_id", id},
            {"user_id", user_opt->id},
            {"user_name", user_opt->name},
            {"text", comment_text},
            {"created_at", now}
        };
        send_json(res, 201, resp);
    };

    svr_.Post(R"(/api/issues/(?:CF-)?(\d+)/comments)", [handle_comment](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_comment(id, req, res);
    });

    // GET /api/my/issues (reported and upvoted issues by authenticated citizen)
    svr_.Get("/api/my/issues", [this, format_issue, get_authenticated_user](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in to view your reports.", "token", "UNAUTHORIZED");
            return;
        }

        auto reported_issues = db_.get_user_reported_issues(user_opt->id);
        auto upvoted_issues = db_.get_user_upvoted_issues(user_opt->id);

        json rep_arr = json::array();
        for (const auto& item : reported_issues) {
            rep_arr.push_back(format_issue(item));
        }

        json upv_arr = json::array();
        for (const auto& item : upvoted_issues) {
            upv_arr.push_back(format_issue(item));
        }

        json resp;
        resp["reported"] = rep_arr;
        resp["upvoted"] = upv_arr;
        resp["reported_count"] = rep_arr.size();
        resp["upvoted_count"] = upv_arr.size();
        send_json(res, 200, resp);
    });

    // PATCH & POST /api/admin/issues/:id/status (admin only, note required, optional after photo)
    auto handle_admin_status_update = [this, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in as administrator.", "token", "UNAUTHORIZED");
            return;
        }

        if (user_opt->role != "admin") {
            send_error(res, 403, "Forbidden: Administrative access required.", "", "FORBIDDEN");
            return;
        }

        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        std::string new_status = get_field(req, "status");
        std::string note = get_field(req, "note");

        if (new_status.empty() && !req.body.empty() && req.body.front() == '{') {
            try {
                json body = json::parse(req.body);
                new_status = body.value("status", "");
                note = body.value("note", "");
            } catch (...) {}
        }

        if (new_status != "in_progress" && new_status != "fixed" && new_status != "reported") {
            send_error(res, 400, "Invalid status. Must be 'in_progress', 'fixed', or 'reported'.", "status", "INVALID_STATUS");
            return;
        }

        while (!note.empty() && (note.front() == ' ' || note.front() == '\t' || note.front() == '\r' || note.front() == '\n')) note.erase(note.begin());
        while (!note.empty() && (note.back() == ' ' || note.back() == '\t' || note.back() == '\r' || note.back() == '\n')) note.pop_back();

        if (note.empty()) {
            send_error(res, 400, "A status update note is required.", "note", "MISSING_NOTE");
            return;
        }

        // Optional After Photo Upload (allowed for any status, especially Fixed)
        if (req.has_file("photo") || req.has_file("after_photo")) {
            auto photo_file = req.has_file("after_photo") ? req.get_file_value("after_photo") : req.get_file_value("photo");
            if (!photo_file.content.empty()) {
                std::string photo_ext, photo_err;
                if (validate_image_file(photo_file, photo_ext, photo_err)) {
                    std::string uploads_dir = "public/uploads";
                    std::error_code ec;
                    std::filesystem::create_directories(uploads_dir, ec);
                    std::filesystem::create_directories("uploads", ec);

                    std::string photo_fn = generate_random_filename("after", photo_ext);
                    std::string photo_p = uploads_dir + "/" + photo_fn;
                    std::string uploads_mirror_p = "uploads/" + photo_fn;

                    {
                        std::ofstream out_f(photo_p, std::ios::binary);
                        if (out_f) out_f.write(photo_file.content.data(), photo_file.content.size());
                    }
                    {
                        std::ofstream out_m(uploads_mirror_p, std::ios::binary);
                        if (out_m) out_m.write(photo_file.content.data(), photo_file.content.size());
                    }

                    std::string web_p = "/uploads/" + photo_fn;
                    db_.add_issue_image(id, web_p, web_p, "fixed");
                }
            }
        }

        std::string old_status;
        if (!db_.update_issue_status(id, user_opt->id, new_status, note, old_status)) {
            send_error(res, 500, "Failed to update issue status in database.", "", "DB_ERROR");
            return;
        }

        char ticket_buf[32];
        std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(id));

        // Push into hand-written notification FIFO Queue and dispatch
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            notification_queue_.enqueue({
                id,
                ticket_buf,
                issue_opt->issue.title,
                old_status,
                new_status,
                note
            });
        }
        process_notification_queue();

        json resp;
        resp["message"] = "Status updated successfully";
        resp["ticket_number"] = ticket_buf;
        resp["old_status"] = old_status;
        resp["status"] = new_status;
        resp["note"] = note;
        resp["updated_at"] = current_timestamp();
        send_json(res, 200, resp);
    };

    svr_.Patch(R"(/api/admin/issues/(?:CF-)?(\d+)/status)", [handle_admin_status_update](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_admin_status_update(id, req, res);
    });

    svr_.Post(R"(/api/admin/issues/(?:CF-)?(\d+)/status)", [handle_admin_status_update](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_admin_status_update(id, req, res);
    });

    // GET /api/notifications (citizen notification feed with unread count)
    svr_.Get("/api/notifications", [this, get_authenticated_user](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in to view notifications.", "token", "UNAUTHORIZED");
            return;
        }

        auto list = db_.get_user_notifications(user_opt->id);
        int64_t unread = db_.get_unread_notifications_count(user_opt->id);

        json arr = json::array();
        for (const auto& n : list) {
            arr.push_back({
                {"id", n.id},
                {"issue_id", n.issue_id},
                {"ticket_number", n.ticket_number},
                {"issue_title", n.issue_title},
                {"message", n.message},
                {"is_read", n.is_read},
                {"created_at", n.created_at}
            });
        }

        json resp;
        resp["notifications"] = arr;
        resp["unread_count"] = unread;
        send_json(res, 200, resp);
    });

    // POST /api/notifications/read (mark notifications as read)
    svr_.Post("/api/notifications/read", [this, get_authenticated_user](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required.", "token", "UNAUTHORIZED");
            return;
        }

        int64_t notif_id = 0;
        try {
            if (!req.body.empty() && req.body.front() == '{') {
                json body = json::parse(req.body);
                notif_id = body.value("id", 0LL);
            }
        } catch (...) {}

        if (notif_id == 0 && req.has_param("id")) {
            try { notif_id = std::stoll(req.get_param_value("id")); } catch (...) {}
        }

        db_.mark_notifications_read(user_opt->id, notif_id);

        json resp;
        resp["message"] = "Notifications marked as read";
        resp["unread_count"] = db_.get_unread_notifications_count(user_opt->id);
        send_json(res, 200, resp);
    });

    // Phase F: GET /api/admin/stats (admin only)
    svr_.Get("/api/admin/stats", [this, get_authenticated_user](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in as administrator.", "token", "UNAUTHORIZED");
            return;
        }
        if (user_opt->role != "admin") {
            send_error(res, 403, "Forbidden: Administrative access required.", "", "FORBIDDEN");
            return;
        }

        auto stats = db_.get_admin_stats(overdue_days_);
        json resp;
        resp["total_issues"] = stats.total_issues;
        resp["total_reported"] = stats.total_reported;
        resp["total_in_progress"] = stats.total_in_progress;
        resp["total_fixed"] = stats.total_fixed;
        resp["total_flagged"] = stats.total_flagged;
        resp["total_overdue"] = stats.total_overdue;
        resp["overdue_days"] = overdue_days_;
        resp["fix_rate_percent"] = stats.fix_rate_percent;
        resp["avg_days_to_fix"] = stats.avg_days_to_fix;
        resp["total_users"] = stats.total_users;
        resp["total_comments"] = stats.total_comments;
        resp["total_messages"] = stats.total_messages;
        resp["issues_per_week"] = db_.get_issues_per_week();
        resp["issues_per_category"] = db_.get_category_breakdown();
        resp["area_scoreboard"] = db_.get_area_scoreboard();
        send_json(res, 200, resp);
    });

    // Phase F: GET /api/admin/flagged (admin only)
    svr_.Get("/api/admin/flagged", [this, get_authenticated_user, format_issue](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in as administrator.", "token", "UNAUTHORIZED");
            return;
        }
        if (user_opt->role != "admin") {
            send_error(res, 403, "Forbidden: Administrative access required.", "", "FORBIDDEN");
            return;
        }

        auto flagged = db_.get_flagged_issues();
        json arr = json::array();
        for (const auto& item : flagged) {
            arr.push_back(format_issue(item));
        }
        json resp;
        resp["flagged"] = arr;
        resp["total"] = arr.size();
        send_json(res, 200, resp);
    });

    // Phase F: DELETE /api/admin/issues/:id (admin only, also remove from Quadtree & Trie & delete files)
    auto handle_admin_delete_issue = [this, get_authenticated_user](int64_t id, const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in as administrator.", "token", "UNAUTHORIZED");
            return;
        }
        if (user_opt->role != "admin") {
            send_error(res, 403, "Forbidden: Administrative access required.", "", "FORBIDDEN");
            return;
        }

        auto issue_opt = db_.get_issue_by_id(id);
        if (!issue_opt.has_value()) {
            send_error(res, 404, "Issue not found.", "id", "NOT_FOUND");
            return;
        }

        char ticket_buf[32];
        std::snprintf(ticket_buf, sizeof(ticket_buf), "CF-%04lld", static_cast<long long>(id));

        // 1. Delete from database & collect physical file paths
        std::vector<std::string> files_to_delete;
        bool deleted = db_.delete_issue(id, files_to_delete);
        if (!deleted) {
            send_error(res, 500, "Failed to delete issue from database.", "", "DELETE_FAILED");
            return;
        }

        // 2. Remove from in-memory Quadtree spatial index
        spatial_index_.remove(static_cast<int>(id));

        // 3. Remove from in-memory Trie search autocomplete index
        search_trie_.remove_by_id(static_cast<int>(id));

        // 4. Delete physical image files from disk
        for (const auto& f : files_to_delete) {
            std::string rel_p = f;
            while (!rel_p.empty() && (rel_p.front() == '/' || rel_p.front() == '\\')) {
                rel_p.erase(rel_p.begin());
            }
            std::error_code ec;
            std::filesystem::remove(rel_p, ec);
            std::filesystem::remove("public/" + rel_p, ec);
        }

        json resp;
        resp["success"] = true;
        resp["deleted_id"] = id;
        resp["ticket_number"] = ticket_buf;
        resp["message"] = "Issue " + std::string(ticket_buf) + " has been permanently deleted.";
        send_json(res, 200, resp);
    };

    svr_.Delete(R"(/api/admin/issues/(?:CF-)?(\d+))", [handle_admin_delete_issue](const httplib::Request& req, httplib::Response& res) {
        int64_t id = 0;
        try { id = std::stoll(req.matches[1].str()); } catch (...) { return; }
        handle_admin_delete_issue(id, req, res);
    });

    // Phase F: GET /api/admin/messages (admin only)
    svr_.Get("/api/admin/messages", [this, get_authenticated_user](const httplib::Request& req, httplib::Response& res) {
        auto user_opt = get_authenticated_user(req);
        if (!user_opt.has_value()) {
            send_error(res, 401, "Authentication required. Please sign in as administrator.", "token", "UNAUTHORIZED");
            return;
        }
        if (user_opt->role != "admin") {
            send_error(res, 403, "Forbidden: Administrative access required.", "", "FORBIDDEN");
            return;
        }

        auto msgs = db_.get_contact_messages();
        json arr = json::array();
        for (const auto& m : msgs) {
            arr.push_back({
                {"id", m.id},
                {"name", m.name},
                {"email", m.email},
                {"message", m.message},
                {"created_at", m.created_at}
            });
        }
        json resp;
        resp["messages"] = arr;
        resp["total"] = arr.size();
        send_json(res, 200, resp);
    });

    // Phase F: POST /api/contact (public endpoint)
    svr_.Post("/api/contact", [this](const httplib::Request& req, httplib::Response& res) {
        std::string name = get_field(req, "name");
        std::string email = get_field(req, "email");
        std::string message = get_field(req, "message");

        if (name.empty() && !req.body.empty() && req.body.front() == '{') {
            try {
                json body = json::parse(req.body);
                name = body.value("name", "");
                email = body.value("email", "");
                message = body.value("message", "");
            } catch (...) {}
        }

        while (!name.empty() && (name.front() == ' ' || name.front() == '\t')) name.erase(name.begin());
        while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();

        if (name.empty()) {
            send_error(res, 400, "Please provide your name.", "name", "MISSING_NAME");
            return;
        }

        if (!is_valid_email_format(email)) {
            send_error(res, 400, "Please enter a valid email address.", "email", "INVALID_EMAIL");
            return;
        }

        while (!message.empty() && (message.front() == ' ' || message.front() == '\t' || message.front() == '\r' || message.front() == '\n')) message.erase(message.begin());
        while (!message.empty() && (message.back() == ' ' || message.back() == '\t' || message.back() == '\r' || message.back() == '\n')) message.pop_back();

        if (message.empty()) {
            send_error(res, 400, "Please enter your message.", "message", "MISSING_MESSAGE");
            return;
        }

        if (message.size() > 2000) {
            send_error(res, 400, "Message cannot exceed 2000 characters.", "message", "MESSAGE_TOO_LONG");
            return;
        }

        int64_t msg_id = db_.add_contact_message(name, email, message);
        if (msg_id <= 0) {
            send_error(res, 500, "Failed to save message. Please try again.", "", "SERVER_ERROR");
            return;
        }

        json resp;
        resp["success"] = true;
        resp["id"] = msg_id;
        resp["message"] = "Thank you. Your message has been received by our municipal team.";
        send_json(res, 201, resp);
    });
}

void Server::start() {
    std::cout << "[Server] CivicFix backend starting on http://" << host_ << ":" << port_ << std::endl;
    svr_.listen(host_.c_str(), port_);
}

void Server::stop() {
    if (svr_.is_running()) {
        svr_.stop();
    }
}

} // namespace server
