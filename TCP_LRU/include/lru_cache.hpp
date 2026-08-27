#pragma once
#include <iostream>
#include <string>
#include <list>
#include <unordered_map>
#include <optional>
#include <mutex>
#include <fstream>
//it is a good poractice not to use namespace std in header fdiles because so std is used in all the files.hpp is called 

class LRUCache{
public:
    LRUCache(size_t capacity){
        capacity_ = capacity;
    }
    void set(const std::string &key, const std::string &value);
    std::optional<std::string> get(const std::string &key);
    bool del(const std::string &key);
    size_t size() const;
    void saveToDisk(const std::string &filename);
    void loadFromDisk(const std::string &filename);

private:
    using Entry = std::pair<std::string, std::string>;
    std::list<Entry> order_;
    size_t capacity_;
    std::unordered_map<std::string, std::list<Entry>::iterator>  index_;
    mutable std::mutex mutex_;
    void touch(std::list<Entry>::iterator it);
};

