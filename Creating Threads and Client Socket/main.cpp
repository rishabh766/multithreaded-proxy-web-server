// Online C++ compiler to run C++ program online
#include <iostream>
#include <pthread.h> 
using namespace std;

struct ClientData{
    int socket;
};

void * handleClient(void * args){
    ClientData * data = static_cast <ClientData*>(args);
    int clientSocket = data -> socket;
    return nullptr;
}

void * threadFunction(void * arg){
    cout << "hello from thread" << endl;
    return nullptr;
}

int main(){
    ClientData * data = new ClientData;
    data -> socket = 5;
    pthread_t tid;
    pthread_t threadID;
    int result = pthread_create(&threadID, nullptr, threadFunction, nullptr);
    pthread_create(&tid, nullptr, handleClient, data);
    if(result != 0){
        cerr << "Error creating thread" << endl;
        return 1;
    }
    pthread_join(threadID, nullptr);
    cout << "Thread Finished" << endl;
    delete data; 
    return 0;
}