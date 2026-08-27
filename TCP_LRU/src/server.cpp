#include "server.hpp"
#include <sstream>
#include <iostream>        // std::cout, std::cerr — for your status/error prints
#include <sys/socket.h>     // socket(), setsockopt(), bind(), listen(), accept(), send(), recv()
#include <netinet/in.h>     // sockaddr_in, INADDR_ANY — the address struct
#include <arpa/inet.h>      // htons() — port byte-order conversion
#include <unistd.h> 
#include <optional> 
#include <thread>

void handleClient(int clientFd, LRUCache &cache){
    std::string buf;
    while(true){
        char ch[1028];
        int connectionFd = recv(clientFd,ch,1028, 0);
        if(connectionFd<=0){
            connectionFd<0 ? std::cout<<"Error in recieving data from client."<<std::endl :std::cout<<"Client Disconnected"<<std::endl ;
            close(clientFd);
            return;
        }
        std::string temp(ch, connectionFd);
        buf.append(temp);
        while(true){
            size_t len = buf.find('\n');
            if(len==std::string::npos) break;
            std::string command = buf.substr(0, len);
            buf.erase(0, len+1);

            std::istringstream iss(command);
            std::string cmd, key, val;

            iss>>cmd;
            if(cmd=="SET"){
                iss>>key>>val;
                cache.set(key, val);
                std::string result = "OK\n";
                send(clientFd, result.c_str(), result.size(), 0);
            }
            else if(cmd=="GET"){
                iss>>key;
                std::optional<std::string> response =  cache.get(key);
                std::string result = response.has_value() ? *response + "\n" : "nil\n";
                send(clientFd,result.c_str(), result.size(), 0);
            }
            else if(cmd == "DEL"){
                iss>>key;
                std::string result =  cache.del(key) == false ? "nil\n" : "OK\n";
                send(clientFd, result.c_str(), result.size(), 0);
            }
            else if(cmd=="SIZE"){
                std::string result =  std::to_string(cache.size()) + "\n";
                send(clientFd, result.c_str(), result.size(), 0);
            }
            else if(cmd=="QUIT"){
                std::string result = "Have a nice day\n";
                send(clientFd, result.c_str(), result.size(), 0);
                close(clientFd);
                return;
            }
        }
    }
}

void runServer(int port, LRUCache &cache){
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if(serverFd<0){
        std::cout<<"Error in creating a Socket"<<std::endl;
        return;
    }
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if(::bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr))<0){
        std::cout<<"Issue in binding port and socket"<<std::endl;
        close(serverFd);
        return;
    }

    if(listen(serverFd, 16)<0){
        std::cout<<"Issue in listening to clients"<<std::endl;
        close(serverFd);
        return;
    }
    std::cout<<"Listening on port: "<<port<<std::endl;
    while(true){
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientFd = accept(serverFd, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if(clientFd<0) continue;
        std::thread clientThread(handleClient, clientFd, std::ref(cache));
        clientThread.detach();
    }
}
