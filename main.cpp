#include <iostream>
#include <thread>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <string>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <httpparser/request.h>
#include <httpparser/httprequestparser.h>
#include <httpparser/response.h>
#include <httpparser/httpresponseparser.h>

using namespace std;
using namespace httpparser;

// LRU Cache Implementation
struct Node {
    string key, value;
    Node *prev, *next;
    Node(const string& k, const string& v) : key(k), value(v), prev(nullptr), next(nullptr) {}
};
class LRUCache {
    int capacity;
    unordered_map<string, Node*> cache;
    Node *head, *tail;
    mutex mtx;
    void addToFront(Node* node) {
        node->next = head;
        node->prev = nullptr;
        if (head) head->prev = node;
        head = node;
        if (!tail) tail = node;
    }
    void removeNode(Node* node) {
        if (node->prev) node->prev->next = node->next;
        else head = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail = node->prev;
    }
    void moveToFront(Node* node) {
        removeNode(node);
        addToFront(node);
    }
public:
    LRUCache(int cap) : capacity(cap), head(nullptr), tail(nullptr) {}
    string get(const string& key) {
        lock_guard<mutex> lock(mtx);
        if (cache.find(key) != cache.end()) {
            Node* node = cache[key];
            moveToFront(node);
            return node->value;
        }
        return "";
    }
    void put(const string& key, const string& value) {
        lock_guard<mutex> lock(mtx);
        if (cache.find(key) != cache.end()) {
            Node* node = cache[key];
            node->value = value;
            moveToFront(node);
        } else {
            Node* node = new Node(key, value);
            addToFront(node);
            cache[key] = node;
            if (cache.size() > capacity) {
                Node* lru = tail;
                removeNode(lru);
                cache.erase(lru->key);
                delete lru;
            }
        }
    }
};

// Fetch from Origin Server using sockets
string fetchFromOrigin(const Request& req) {
    // --- Theory & Explanation ---
    // This function connects to the origin server, forwards the client's HTTP request,
    // receives the HTTP response, and returns it as a string.
    // Steps:
    // 1. Extract host and port from the request headers.
    // 2. Create a socket and connect to the origin server.
    // 3. Send the raw HTTP request.
    // 4. Receive the raw HTTP response.
    // 5. Return the response string.
    //
    // In production, you'd resolve the host to an IP and handle redirects, chunked encoding, etc.
    // Here, we use a hardcoded IP for demonstration.
    string host;
    int port = 80;
    for (const auto& h : req.headers) {
        if (h.name == "Host") {
            host = h.value;
            size_t colon = host.find(":");
            if (colon != string::npos) {
                port = stoi(host.substr(colon + 1));
                host = host.substr(0, colon);
            }
            break;
        }
    }
    // For demo, use example.com IP. For real use, resolve host.
    string ip = "93.184.216.34"; // example.com
    int origin_fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in origin_addr{};
    origin_addr.sin_family = AF_INET;
    origin_addr.sin_port = htons(port);
    origin_addr.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(origin_fd, (struct sockaddr*)&origin_addr, sizeof(origin_addr)) < 0) {
        close(origin_fd);
        return "HTTP/1.0 502 Bad Gateway\r\n\r\n";
    }
    // Reconstruct the raw HTTP request
    string request = req.method + " " + req.uri + " " + req.version + "\r\n";
    for (const auto& h : req.headers) request += h.name + ": " + h.value + "\r\n";
    request += "\r\n" + req.content;
    send(origin_fd, request.c_str(), request.size(), 0);
    char buffer[8192] = {0};
    int bytes = recv(origin_fd, buffer, sizeof(buffer)-1, 0);
    string response(buffer, bytes > 0 ? bytes : 0);
    close(origin_fd);
    return response;
}

// Client Handler
void handleClient(int clientSocket, LRUCache& cache) {
    char buffer[8192] = {0};
    int bytes = recv(clientSocket, buffer, sizeof(buffer)-1, 0);
    if (bytes <= 0) { close(clientSocket); return; }
    // Parse HTTP request using httpparser
    Request req;
    HttpRequestParser parser;
    HttpRequestParser::ParseResult res = parser.parse(req, buffer, buffer + bytes);
    if (res != HttpRequestParser::ParsingCompleted) {
        string error = "HTTP/1.0 400 Bad Request\r\n\r\n";
        send(clientSocket, error.c_str(), error.size(), 0);
        close(clientSocket);
        return;
    }
    string cacheKey = req.method + req.uri;
    string cached = cache.get(cacheKey);
    string response;
    if (!cached.empty()) {
        response = cached;
    } else {
        response = fetchFromOrigin(req);
        // Optionally, parse response for validation
        Response resp;
        HttpResponseParser respParser;
        HttpResponseParser::ParseResult respRes = respParser.parse(resp, response.c_str(), response.c_str() + response.size());
        if (respRes == HttpResponseParser::ParsingCompleted) {
            // You can inspect resp.status_code, resp.headers, resp.content, etc.
        }
        cache.put(cacheKey, response);
    }
    send(clientSocket, response.c_str(), response.size(), 0);
    close(clientSocket);
}

// Main Server
int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 10);
    LRUCache cache(100); // Shared cache instance
    vector<thread> threads;
    cout << "Proxy server running on port 8080..." << endl;
    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd < 0) continue;
        threads.emplace_back(handleClient, client_fd, ref(cache));
    }
    for (auto& t : threads) t.join();
    close(server_fd);
    return 0;
}
