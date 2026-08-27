#include "lru_cache.hpp"
#include <sstream>

void LRUCache::touch(std::list<Entry>::iterator it){
    order_.splice(order_.begin(), order_, it);
}

void LRUCache::set(const std::string &key, const std::string &value){
    std::lock_guard<std::mutex> lock(mutex_);
    if(index_.count(key)){
        index_[key]->second = value;
        touch(index_[key]);
        return;
    }
    order_.emplace_front(key, value);
    index_[key] = order_.begin();

    if(index_.size()>capacity_){
        index_.erase(order_.back().first);
        order_.pop_back();
    }
}

std::optional<std::string> LRUCache::get(const std::string &key){
    std::lock_guard<std::mutex> lock(mutex_);
    if(!index_.count(key)){
        return std::nullopt;
    }
    touch(index_[key]);
    return index_[key]->second;
}

bool LRUCache::del(const std::string &key){
    std::lock_guard<std::mutex> lock(mutex_);
    if(!index_.count(key)){
        return false;
    }
    order_.erase(index_[key]);
    index_.erase(key);
    return true;

}

size_t LRUCache::size() const{
    std::lock_guard<std::mutex> lock(mutex_);
    return index_.size();
}

void LRUCache::saveToDisk(const std::string &filename){
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream file(filename);
    if(!file.is_open()){
        std::cout<<"Could not open the file"<<std::endl;
        return;
    }
    for(auto it = order_.rbegin();it!=order_.rend();it++){
        file<<it->first<<" "<<it->second<<"\n";
    }
    file.close();
}

void LRUCache::loadFromDisk(const std::string &filename){
    std::ifstream file(filename);
    if(!file.is_open()){
        std::cout<<"Could not load the history"<<std::endl;
        return;
    }
    std::string line;
    while(std::getline(file, line)){
        std::istringstream iss(line);
        std::string key, val;
        iss>>key>>val;
        set(key, val);
    }
    file.close();
}

