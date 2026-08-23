#pragma once
#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <vector>

template <typename Type>
class UniqueList
{
    private:
    std::vector<Type> values;

    public:
    using iterator = typename std::vector<Type>::iterator;
    using const_iterator = typename std::vector<Type>::const_iterator;

    UniqueList() = default;

    UniqueList(std::initializer_list<Type> value)
    {
        for(const auto& item : value)
        {
            insert(item);
        }
    }

    explicit UniqueList(const std::vector<Type>& value)
    {
        for(const auto& item : value)
        {
            insert(item);
        }
    }

    bool isNonExist(const Type& value) const
    {
        return std::find(values.begin(), values.end(), value) == values.end();
    }

    iterator find(const Type& value)
    {
        return std::find(values.begin(), values.end(), value);
    }

    const_iterator find(const Type& value) const
    {
        return std::find(values.begin(), values.end(), value);
    }

    bool insert(const Type& data)
    {
        if(isNonExist(data))
        {
            values.push_back(data);
            return true;
        }
        return false;
    }

    template <typename InputIt>
    void insert(InputIt first, InputIt last)
    {
        for(auto it = first; it != last; ++it)
        {
            insert(*it);
        }
    }

    void insertWithUniqueCheck(Type data)
    {
        values.push_back(data);
    }
    std::size_t erase(const Type& value)
    {
        auto it = find(value);
        if(it == values.end())
        {
            return 0;
        }
        values.erase(it);
        return 1;
    }

    void remove(std::size_t index)
    {
        if(index >= values.size())
        {
            throw std::out_of_range("Index out of bound");
        }
        values.erase(values.begin() + index);
    }

    const Type& get(std::size_t index) const
    {
        if(index >= values.size())
        {
            throw std::out_of_range("Index out of bound");
        }
        return values[index];
    }

    const Type& operator[](std::size_t index) const
    {
        return get(index);
    }

    void extend(const std::vector<Type>& value)
    {
        insert(value.begin(), value.end());
    }

    void extend(const UniqueList<Type>& value)
    {
        insert(value.begin(), value.end());
    }

    void extend(std::initializer_list<Type> value)
    {
        insert(value.begin(), value.end());
    }

    std::size_t size() const
    {
        return values.size();
    }

    bool empty() const
    {
        return values.empty();
    }

    void clear()
    {
        values.clear();
    }

    iterator begin() { return values.begin(); }
    iterator end() { return values.end(); }
    const_iterator begin() const { return values.begin(); }
    const_iterator end() const { return values.end(); }

    bool operator==(const UniqueList<Type>& other) const
    {
        if(values.size() != other.values.size())
        {
            return false;
        }
        for(const auto& value : values)
        {
            if(other.isNonExist(value))
            {
                return false;
            }
        }
        return true;
    }

    bool operator!=(const UniqueList<Type>& other) const
    {
        return !(*this == other);
    }

    bool operator<(const UniqueList<Type>& other) const
    {
        std::vector<Type> lhs = values;
        std::vector<Type> rhs = other.values;
        std::sort(lhs.begin(), lhs.end());
        std::sort(rhs.begin(), rhs.end());
        return lhs < rhs;
    }

    bool equalWithOrder(const UniqueList<Type>& other) const
    {
        for(std::size_t i = 0; i < values.size(); ++i)
        {
            if(values[i] != other.values[i])
            {
                return false;
            }
        }
        return true;
    }
    Type& operator[](std::size_t index)
    {
        if(index >= values.size())
            throw std::out_of_range("Index out of bound");
        return values[index];
    }

};
