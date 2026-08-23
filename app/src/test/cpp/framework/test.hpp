#pragma once

#include <vector>
#include <string>
#include <functional>
#include <iostream>
#include <cassert>
class Test
{
    private:
        int code;
        std::string name;
        std::string description;
        std::function<void()> test;
    public:
        Test(int code,std::string name,std::string description,std::function<void()> test) : code(code), name(name), description(description), test(test) {}
        int getCode() {
            return code;
        }
        std::string getName() {
            return name;
        }
        std::string getDescription() {
            return description;
        }
        void run() {
            test();
        }
};
class TestRegistry
{
    public:
    static std::vector<Test>& getTests()
    {
       static std::vector<Test> tests;
       return tests;
    }
};

#define TEST(code,name,description) \
    static void test_##code(); \
    static bool init_test_##code = ([]() { \
        TestRegistry::getTests().push_back(Test(code, name, description, test_##code)); \
        return true; \
    })(); \
    static void test_##code()

#define EQUAL(a, b) \
    if((a) != (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] but got [" << (b) << "]" << std::endl; \
        assert(false); \
    }

#define ASSERT(cond) \
    if(!(cond)) { \
        std::cerr << "FAIL: assertion failed: " << #cond << std::endl; \
        assert(false); \
    }
#define ASSERT_NOT(cond) \
    if((cond)) { \
        std::cerr << "FAIL: assertion failed: " << #cond << std::endl; \
        assert(false); \
    }
#define ASSERT_THROW(statement, exception_type) \
    { \
        bool thrown = false; \
        try { \
            statement; \
        } catch (const exception_type&) { \
            thrown = true; \
        } catch (const std::exception& e) { \
            std::cerr << "FAIL: expected exception of type " << #exception_type << " but got a different type " << e.what() << std::endl; \
            assert(false); \
        } \
        if (!thrown) { \
            std::cerr << "FAIL: expected exception of type " << #exception_type << " but no exception was thrown" << std::endl; \
            assert(false); \
        } \
    }

#define ASSERT_NO_THROW(statement) \
    { \
        try { \
            statement; \
        } catch (const std::exception& e) { \
            std::cerr << "FAIL: expected no exception but got an exception " << e.what() << std::endl; \
            assert(false); \
        } \
    }
#define NOT_EQUAL(a, b) \
    if((a) == (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] to not equal [" << (b) << "]" << std::endl; \
        assert(false); \
    }

#define GREATER(a, b) \
    if((a) <= (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] to be greater than [" << (b) << "]" << std::endl; \
        assert(false); \
    }

#define LESS(a, b) \
    if((a) >= (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] to be less than [" << (b) << "]" << std::endl; \
        assert(false); \
    }

#define GREATER_EQUAL(a, b) \
    if((a) < (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] to be greater than or equal to [" << (b) << "]" << std::endl; \
        assert(false); \
    }

#define LESS_EQUAL(a, b) \
    if((a) > (b)) { \
        std::cerr << "FAIL: expected [" << (a) << "] to be less than or equal to [" << (b) << "]" << std::endl; \
        assert(false); \
    }