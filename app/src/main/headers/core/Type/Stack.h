#pragma once

template <typename type>
class Stack
{
    public:
        std::vector<type> stack;
        Stack() {}
        void push(type item) {
            stack.push_back(item);
        }
        type pop() {
            type item = stack.back();
            stack.pop_back();
            return item;
        }
        type peek() {
            return stack.back();
        }
        bool isEmpty() {
            return stack.empty();
        }
};