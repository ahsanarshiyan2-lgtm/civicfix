#pragma once

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <cstdint>
#include "../../third_party/sqlite3/sqlite3.h"
#include "../../third_party/nlohmann/json.hpp"

namespace db {

struct User {
    int64_t id{0};
    std::string name;
    std::string email;
    std::string password_hash;
    std::string salt;
    std::string role; // 'user' or 'admin'
    int64_t created_at{0};
};

struct Session {
    std::string token;
    int64_t user_id{0};
    int64_t created_at{0};
    int64_t expires_at{0};
};

struct Category {
    int64_t id{0};
    std::string name;
    std::string icon_key;
};

struct IssueImage {
    int64_t id{0};
    int64_t issue_id{0};
    std::string file_path;
    std::string thumb_path;
    std::string kind; // 'report' or 'fixed'
    int64_t created_at{0};
};

struct Issue {
    int64_t id{0};
    int64_t user_id{0};
    std::string title;
    std::string description;
    int64_t category_id{0};
    double latitude{0.0};
    double longitude{0.0};
    std::string address_text;
    std::string area_name;
    std::string status; // 'reported', 'in_progress', 'fixed'
    int64_t upvote_count{0};
    int64_t flag_count{0};
    int64_t created_at{0};
    int64_t updated_at{0};
    int64_t fixed_at{0};
};

struct IssueDetail {
    Issue issue;
    std::string category_name;
    std::string category_icon;
    std::string user_name;
    std::vector<IssueImage> images;
    std::string latest_note;
};

// Phase E: Status updates, comments, and notifications
struct StatusUpdate {
    int64_t id{0};
    int64_t issue_id{0};
    int64_t admin_id{0};
    std::string admin_name;
    std::string old_status;
    std::string new_status;
    std::string note;
    int64_t created_at{0};
};

struct Comment {
    int64_t id{0};
    int64_t issue_id{0};
    int64_t user_id{0};
    std::string user_name;
    std::string text;
    int64_t created_at{0};
};

struct Notification {
    int64_t id{0};
    int64_t user_id{0};
    int64_t issue_id{0};
    std::string message;
    bool is_read{false};
    int64_t created_at{0};
    std::string ticket_number;
    std::string issue_title;
};

struct PublicStats {
    int64_t total_reported{0};
    int64_t total_fixed{0};
    int64_t total_in_progress{0};
    int64_t total_open{0};
    int64_t total_overdue{0};
    double fix_rate_percent{0.0};
    double avg_days_to_fix{0.0};
};

// Phase F: Admin & Contact structs
struct ContactMessage {
    int64_t id{0};
    std::string name;
    std::string email;
    std::string message;
    int64_t created_at{0};
};

struct AdminStats {
    int64_t total_issues{0};
    int64_t total_reported{0};
    int64_t total_in_progress{0};
    int64_t total_fixed{0};
    int64_t total_flagged{0};
    int64_t total_overdue{0};
    double fix_rate_percent{0.0};
    double avg_days_to_fix{0.0};
    int64_t total_users{0};
    int64_t total_comments{0};
    int64_t total_messages{0};
};

class Database {
private:
    sqlite3* db_{nullptr};
    std::string db_path_;

    void execute_sql(const std::string& sql);
    void create_tables();
    void seed_data();

public:
    explicit Database(const std::string& db_path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* get_raw_handle() const { return db_; }

    // User operations (prepared statements for complete SQL injection safety)
    std::optional<User> get_user_by_email(const std::string& email);
    std::optional<User> get_user_by_id(int64_t id);
    int64_t create_user(const std::string& name,
                        const std::string& email,
                        const std::string& password_hash,
                        const std::string& salt,
                        const std::string& role = "user");
    std::vector<User> get_all_users();

    // Session operations
    bool create_session(const std::string& token, int64_t user_id, int64_t expires_at);
    std::optional<Session> get_session(const std::string& token);
    bool delete_session(const std::string& token);
    std::vector<Session> get_active_sessions(int64_t now_ts);
    bool update_session_expiry(const std::string& token, int64_t new_expires_at);

    // Categories and issues count
    int64_t get_issues_count();
    int64_t get_categories_count();
    std::vector<Category> get_all_categories();

    // Phase B Seed Step: Attach images to seed issues
    void seed_issue_images_if_empty();

    // Phase B Home Page Queries
    std::vector<IssueDetail> get_all_issues_unfiltered();
    std::vector<IssueDetail> get_issues(const std::string& status,
                                        int64_t category_id,
                                        const std::string& search,
                                        const std::string& sort,
                                        int page,
                                        int limit,
                                        int64_t& out_total);

    std::vector<IssueDetail> get_recently_fixed(int limit = 6);

    // interim SQL version, replaced by the Max-Heap in Phase D
    std::vector<IssueDetail> get_top_issues(int limit = 10);

    PublicStats get_public_stats();
    std::vector<nlohmann::json> get_area_scoreboard();
    std::vector<nlohmann::json> get_category_breakdown();

    // Phase C: Issue Creation & Duplicate Detection
    struct NearbyIssue {
        int64_t id{0};
        std::string ticket_number;
        std::string title;
        std::string description;
        int64_t category_id{0};
        double latitude{0.0};
        double longitude{0.0};
        std::string address_text;
        std::string area_name;
        std::string status;
        int64_t upvote_count{0};
        double distance_meters{0.0};
        int64_t created_at{0};
    };

    int64_t create_issue(int64_t user_id,
                         const std::string& title,
                         const std::string& description,
                         int64_t category_id,
                         double latitude,
                         double longitude,
                         const std::string& address_text,
                         const std::string& area_name);

    int64_t add_issue_image(int64_t issue_id,
                            const std::string& file_path,
                            const std::string& thumb_path,
                            const std::string& kind = "report");

    // interim version: SQL bounding box plus haversine, replaced by the Quadtree in Phase D
    std::vector<NearbyIssue> get_nearby_issues(double lat, double lng, int64_t category_id, double radius_meters = 100.0);
    
    std::optional<IssueDetail> get_issue_by_id(int64_t id);

    // Phase E: Issue Social & Lifecycle Operations
    bool toggle_upvote(int64_t user_id, int64_t issue_id, bool& out_upvoted, int64_t& out_new_count);
    bool flag_issue(int64_t user_id, int64_t issue_id, int64_t& out_new_count);
    bool has_user_upvoted(int64_t user_id, int64_t issue_id);
    bool has_user_flagged(int64_t user_id, int64_t issue_id);
    int64_t add_comment(int64_t user_id, int64_t issue_id, const std::string& text);
    std::vector<Comment> get_issue_comments(int64_t issue_id);
    int64_t get_last_comment_time(int64_t user_id);
    std::vector<StatusUpdate> get_status_history(int64_t issue_id);
    bool update_issue_status(int64_t issue_id, int64_t admin_id, const std::string& new_status, const std::string& note, std::string& out_old_status);
    std::vector<int64_t> get_subscribers_for_issue(int64_t issue_id);
    void add_notification(int64_t user_id, int64_t issue_id, const std::string& message);
    std::vector<Notification> get_user_notifications(int64_t user_id);
    int64_t get_unread_notifications_count(int64_t user_id);
    bool mark_notifications_read(int64_t user_id, int64_t notification_id = 0);
    std::vector<IssueDetail> get_user_reported_issues(int64_t user_id);
    std::vector<IssueDetail> get_user_upvoted_issues(int64_t user_id);

    // Phase F: Admin Dashboard, Contact & Extended Statistics
    AdminStats get_admin_stats(int overdue_days = 7);
    std::vector<IssueDetail> get_flagged_issues();
    bool delete_issue(int64_t issue_id, std::vector<std::string>& out_files_to_delete);
    int64_t add_contact_message(const std::string& name, const std::string& email, const std::string& message);
    std::vector<ContactMessage> get_contact_messages();
    std::vector<nlohmann::json> get_issues_per_week();
    int64_t get_overdue_issues_count(int overdue_days = 7);
};

} // namespace db
