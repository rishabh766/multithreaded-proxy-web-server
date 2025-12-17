#include <iostream>
#include <thread>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h> 
#include <cstring.h>
#include <unordered_map>
#include <mutex>
using namespace std;

struct Node{
    int key;
    int value;
    Node * prev;
    Node * next;
    Node(int k, int v) : key(k), value(v), prev(nullptr), next(nullptr){}
};

struct LRU{
private:
    int capacity;
    unordered_map <int, Node*> cache;
    Node* head;
    Node* tail;
    mutex mt;
    
    void addToFront(Node* node){
        node -> next = head;
        node -> prev = nullptr;
        if(head) head -> prev = node;
        head = node;
        if(!tail) tail = node;
    }
    void removeNode(Node * node){
        if(node -> prev){
            node -> prev -> next = node -> next; 
        }
        else head = node -> next;
        if(node -> next){
            node -> next -> prev = node -> prev;
        }
        else tail = node -> prev;
    }
    void moveToFront(Node* node){
        removeNode(node);
        addToFront(node);
    }
    void evictIfNeeded(){
        if(cache.size() > capacity){
            Node * lru = tail;
            removeNode(lru);
            cache.erase(lru -> key);
            delete lru;
        }
    }
public: 
    LRU(int cap);
    int get(int key){
        lock_guard<mutex>lock(mtx);
        if(cache.find(key) != cache.end()){
            Node * node = cache[key];
            moveToFront(node);
            return node -> value;
        }
        return -1;
    }
    void put(int key, int value){
        lock_guard<mutex> lock(mtx);
        if(cache.find(key) != cache.end()){
            Node * node = cache[key];
            node -> value = value;
            moveToFront(node);
        }else{
            Node * node = new Node(key, value);
            addToFront(node);
            cache[key] = node;
            if(cache.size() > capacity){
                Node * lru = tail;
                removeNode(lru);
                cache.erase(lru -> key);
                delete lru;
            }
        }
    }
}

LRU cache(100);
void handleClient(int clientSocket) {
    char buffer[4096] = {0};
    int bytes = recv(clientSocket, buffer, sizeof(buffer)-1, 0);
    if (bytes <= 0) {
        close(clientSocket);
        return;
    }
    int key = hash<string>{}(string(buffer)); // Example: hash request as key
    int cached = cache.get(key);
    if (cached != -1) {
        string response = "Cached: " + to_string(cached);
        send(clientSocket, response.c_str(), response.size(), 0);
    } else {
        // Simulate fetching from origin (here, just echo back)
        string response = "Origin: " + string(buffer);
        cache.put(key, 42); // Store dummy value for demo
        send(clientSocket, response.c_str(), response.size(), 0);
    }
    close(clientSocket);
}
int main(){
    int server_fd = socket(AF_INTET, SOCK_STREAM, 0);
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);
    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 10);
    vector<thread> threads;
    while(true){
        int client_fd = accept(server_fd, nullptr, nullptr);
        if(client_fd < 0) continue;
        threads.emplace_back(handleClient, client_fd);
    }
    for(auto& t:threads) t.join();
    close(server_fd);
    return 0;
}


