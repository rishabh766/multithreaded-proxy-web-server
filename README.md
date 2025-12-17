Multithreaded Proxy Web Server
A high-performance HTTP proxy server built in C++ that handles multiple concurrent client requests. This project implements a custom LRU (Least Recently Used) Cache to minimize latency by storing frequently accessed resources and reducing the load on origin servers.

🚀 Features
Multithreaded Architecture: Utilizes std::thread to spawn a new thread for every client connection, ensuring non-blocking operations and high concurrency.

Thread-Safe LRU Cache: Implements a custom LRU cache using a combination of a Doubly Linked List and Unordered Map. Access to the cache is synchronized using std::mutex and std::lock_guard to prevent race conditions.

HTTP Request Parsing: Integrates with httpparser to decode incoming HTTP requests (Methods, Headers, URI).

Origin Server Fetching: Automatically forwards cache misses to the destination server (Origin) via TCP sockets and relays the response back to the client.

Connection Management: Handles socket creation, binding, listening, and graceful closure of connections.

🛠️ Tech Stack
Language: C++ (Standard Library)

Networking: BSD Sockets API (sys/socket.h, netinet/in.h, arpa/inet.h)

Concurrency: std::thread, std::mutex

Data Structures: Hash Map (std::unordered_map), Doubly Linked List (Custom implementation)

Dependencies: httpparser (for parsing HTTP traffic)

📂 Project Structure
Plaintext

├── main.cpp                # Entry point: Server setup, Thread pool, LRU integration
├── LRU Cache/              # Component logic for the caching mechanism
├── Creating Threads.../    # Prototype logic for socket handling
└── README.md               # Project Documentation
⚙️ How It Works
Initialization: The server starts on port 8080 and initializes a shared LRUCache with a fixed capacity (e.g., 100 entries).

Request Handling: When a client connects, the main thread accepts the connection and spawns a worker thread.

Parsing & Lookup:

The worker thread receives the HTTP request.

It generates a unique key (Method + URI) and checks the LRU Cache.

Cache Hit vs. Miss:

Hit: The cached response is immediately returned to the client (Fast path).

Miss: The server opens a socket connection to the Origin Server (extracted from the Host header), fetches the fresh content, updates the Cache (evicting old entries if full), and sends the data to the client.

🔧 Setup & Installation
Prerequisites
C++ Compiler (g++ or clang++)

pthread library (usually included in UNIX systems)

httpparser library (Ensure headers are in your include path)

Build Instructions
Bash

# Compile the main server file
g++ main.cpp -o proxy_server -lpthread

# Run the server
./proxy_server
Testing
Once running, you can test the proxy using curl:

Bash

# Configure curl to use your proxy (running on localhost:8080)
curl -x http://localhost:8080 http://example.com
⚠️ Current Limitations (Demo Mode)
IP Resolution: The current fetchFromOrigin implementation uses a hardcoded demo IP (93.184.216.34 for example.com) to demonstrate socket connectivity. In a production environment, a DNS resolution step (gethostbyname) would be added to dynamically resolve the Host header.

HTTP Support: Currently optimized for HTTP/1.0 and simple HTTP/1.1 requests.

🔮 Future Improvements
Implement getaddrinfo for dynamic DNS resolution.

Add support for HTTPS (CONNECT method tunneling).

Implement a thread pool instead of "thread-per-client" to reduce overhead on high load.

Add persistent logging for traffic analysis.
