#pragma once

#include <string>
#include <memory>
#include "../db/Database.hpp"
#include "../ds/HashTable.hpp"
#include "../ds/Quadtree.hpp"
#include "../ds/Trie.hpp"
#include "../ds/MaxHeap.hpp"
#include "../ds/MergeSort.hpp"
#include "../ds/Queue.hpp"
#include "../../third_party/httplib/httplib.h"
#include "../../third_party/nlohmann/json.hpp"

namespace server {

struct NotificationJob {
    int64_t issue_id{0};
    std::string ticket_number;
    std::string issue_title;
    std::string old_status;
    std::string new_status;
    std::string note;
};

class Server {
private:
    std::string host_;
    int port_;
    std::string static_dir_;
    int64_t session_timeout_seconds_;
    int overdue_days_{7};

    db::Database& db_;

    // Hand-written Hash Tables for O(1) performance in memory
    // 1. Session token lookup: token -> db::Session
    ds::HashTable<std::string, db::Session> session_cache_;

    // 2. Email lookup: email -> user_id
    ds::HashTable<std::string, int64_t> email_cache_;

    // Hand-written 2D Quadtree for fast spatial queries (nearby proximity & map bounds)
    ds::Quadtree spatial_index_;

    // Hand-written Trie for fast prefix search and auto-complete suggestions
    ds::Trie search_trie_;

    // Hand-written FIFO Queue for notification delivery
    ds::Queue<NotificationJob> notification_queue_;
    std::mutex queue_mutex_;

    httplib::Server svr_;

    void setup_routes();
    void setup_logging();
    void warm_caches();
    void index_issue_ds(const db::IssueDetail& item);
    void process_notification_queue();

    std::string extract_token(const httplib::Request& req) const;

public:
    Server(const std::string& host,
           int port,
           const std::string& static_dir,
           int64_t session_timeout_seconds,
           db::Database& database,
           int overdue_days = 7);

    ~Server();

    void start();
    void stop();

    // Accessors for testing
    ds::HashTable<std::string, db::Session>& get_session_cache() { return session_cache_; }
    ds::HashTable<std::string, int64_t>& get_email_cache() { return email_cache_; }
};

} // namespace server
