#include "server.hpp"
#include <cstdlib>
#include <csignal> 
#include <thread>
#include <chrono>
 
std::string filename = "data/store.txt";
volatile sig_atomic_t shouldShutDown = 0;

void signalHandler(int signum){
    shouldShutDown = 1;
}

void sigCheck(LRUCache &cache){
    while(true){
        if(shouldShutDown == 1){
            cache.saveToDisk(filename);
            break;
        }
        else{
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }
    std::exit(0);
}


int main(int argc, char* argv[]){
    int port;
    int size;

    if(argc<=1) port=7171;
    else port = atoi(argv[1]);

    if(argc<=2) size =100;
    else size = atoi(argv[2]);
    
    LRUCache cache(size);
    cache.loadFromDisk(filename);

    std::signal(SIGINT, signalHandler);
    std::thread signalChecker(sigCheck, std::ref(cache));
    signalChecker.detach();

    runServer(port, cache);
    return 0;
}
