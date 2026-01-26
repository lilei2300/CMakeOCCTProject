// Params.hpp
#pragma once

#include <any>
#include <string>
#include <unordered_map>
#include <typeinfo>
#include <stdexcept>

class Params {
public:
    // 插入参数（支持任意可拷贝类型）
    template<typename T>
    Params& set(const std::string& key, T&& value) {
        data_[key] = std::forward<T>(value);
        return *this;
    }

    // 获取参数（类型必须匹配）
    template<typename T>
    T get(const std::string& key) const {
        auto it = data_.find(key);
        if (it == data_.end()) {
            throw std::out_of_range("Params: key '" + key + "' not found");
        }
        try {
            return std::any_cast<T>(it->second);
        }
        catch (const std::bad_any_cast& e) {
            throw std::invalid_argument(
                "Params: type mismatch for key '" + key +
                "'. Expected: " + typeid(T).name()
            );
        }
    }

    // 检查是否存在某个 key
    bool has(const std::string& key) const {
        return data_.count(key) > 0;
    }

    // 清空所有参数
    void clear() {
        data_.clear();
    }

private:
    std::unordered_map<std::string, std::any> data_;
};