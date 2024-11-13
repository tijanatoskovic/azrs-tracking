#pragma once 
#include <string>

class GitObject {
public:
    virtual std::string describe() const = 0;
   
    virtual std::string getId() const = 0;

    virtual ~GitObject() = default;
};