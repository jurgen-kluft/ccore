#include "ccore/c_debug.h"
#include "cunittest/cunittest.h"

using namespace ncore;

UNITTEST_SUITE_BEGIN(debug)
{
    UNITTEST_FIXTURE(main)
    {
        struct panic_exception
        {
        };

        class test_panic_handler_t : public panichandler_t
        {
        public:
            s32         m_calls;
            const char* m_file;
            s32         m_line;
            const char* m_expression;
            const char* m_message;

            test_panic_handler_t()
                : m_calls(0), m_file(nullptr), m_line(0), m_expression(nullptr), m_message(nullptr)
            {
                gSetPanicHandler(this);
            }

            ~test_panic_handler_t() { gSetPanicHandler(nullptr); }

            bool handle_panic(const char* fileName, s32 lineNumber, const char* exprString, const char* messageString)
            {
                ++m_calls;
                m_file       = fileName;
                m_line       = lineNumber;
                m_expression = exprString;
                m_message    = messageString;
#ifndef _NO_EXCEPTIONS
                throw panic_exception();
#else
                return false;
#endif
            }
        };

        UNITTEST_FIXTURE_SETUP() {}
        UNITTEST_FIXTURE_TEARDOWN() {}

        UNITTEST_TEST(passing_conditions_do_not_call_handler)
        {
            test_panic_handler_t handler;
            s32 evaluations = 0;
            s32 messages    = 0;
            PANIC(++evaluations == 1);
            PANICS(++evaluations == 2, (++messages, "message"));
            CHECK_EQUAL(2, evaluations);
            CHECK_EQUAL(0, messages);
            CHECK_EQUAL(0, handler.m_calls);
        }

#ifndef _NO_EXCEPTIONS
        UNITTEST_TEST(panic_passes_location_and_expression_to_handler)
        {
            test_panic_handler_t handler;
            s32 evaluations = 0;
            const s32 line = __LINE__ + 1;
            CHECK_THROW(PANIC(++evaluations == 0), panic_exception);
            CHECK_EQUAL(1, evaluations);
            CHECK_EQUAL(1, handler.m_calls);
            CHECK_EQUAL(__FILE__, handler.m_file);
            CHECK_EQUAL(line, handler.m_line);
            CHECK_EQUAL("++evaluations == 0", handler.m_expression);
            CHECK_NULL(handler.m_message);
        }

        UNITTEST_TEST(panics_passes_message_to_handler)
        {
            test_panic_handler_t handler;
            s32 evaluations = 0;
            const s32 line = __LINE__ + 1;
            CHECK_THROW(PANICS(++evaluations == 0, "allocation failed"), panic_exception);
            CHECK_EQUAL(1, evaluations);
            CHECK_EQUAL(1, handler.m_calls);
            CHECK_EQUAL(__FILE__, handler.m_file);
            CHECK_EQUAL(line, handler.m_line);
            CHECK_EQUAL("++evaluations == 0", handler.m_expression);
            CHECK_EQUAL("allocation failed", handler.m_message);
        }

#if defined(TARGET_TEST) && defined(D_ASSERT) && defined(TARGET_DEBUG)
        UNITTEST_TEST(reset_restores_default_panic_handler)
        {
            test_panic_handler_t handler;
            gSetPanicHandler(nullptr);
            bool caught = false;
            UT_TRY_BEGIN
                PANIC(false);
            UT_CATCH_ALL
                caught = true;
            UT_CATCH_END
            CHECK(caught);
            CHECK_EQUAL(0, handler.m_calls);
        }
#endif
#endif
    }
}
UNITTEST_SUITE_END
