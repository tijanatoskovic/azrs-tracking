#include "File.hpp"

File::File(const std::string& path) : _path(path) {
    if(!_path.empty()) {
        size_t pos = _path.find_last_of("/");
        if (pos != std::string::npos) {
            _name = _path.substr(pos + 1);
            _parent = _path.substr(0, pos);
        } else {
            _name = _path;
            _parent = "";
        }
    }else {
        _name = "";
        _parent = "";
    }
}

File::~File() {}

const std::string &File::getPath() const {
    return _path;
}

const std::string File::getName() const {
    return _name;
}


const std::string File::getParent() const {
    return _parent;
}
