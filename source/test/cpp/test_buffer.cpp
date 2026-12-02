#include "ccore/c_array.h"
#include "ccore/c_buffer.h"
#include "ccore/c_runes.h"
#include "cunittest/cunittest.h"

using namespace ncore;

UNITTEST_SUITE_BEGIN(buffer)
{
    UNITTEST_FIXTURE(main)
    {
        UNITTEST_FIXTURE_SETUP() {}
        UNITTEST_FIXTURE_TEARDOWN() {}

        static u8 s_data1[32];
        static u8 s_data2[32];

        static u8 s_data3[2048];

        UNITTEST_TEST(test_buffer32)
        {
            buffer_t buf1(s_data1, s_data1 + 32, s_data1 + 32);
            buffer_t buf2(s_data2, s_data2 + 32, s_data2 + 32);
            buf1.fill(1);
            buf2.fill(2);

            CHECK_TRUE(buf1 != buf2);
            CHECK_FALSE(buf1 == buf2);

            CHECK_TRUE(buf1 < buf2);
            CHECK_TRUE(buf2 > buf1);

            buf1 = buf2;
            CHECK_TRUE(buf1 == buf2);
            CHECK_FALSE(buf1 != buf2);
        }

        UNITTEST_TEST(test_binary_reader)
        {
            buffer_t buffer(s_data3, s_data3 + 2048);
            binary_writer_t writer = buffer.writer();

            CHECK_EQUAL(0, writer.skip(16));
            CHECK_EQUAL(16, writer.pos());
            writer.write(false);
            CHECK_EQUAL(17, writer.pos());
            writer.write((u8)1);
            CHECK_EQUAL(18, writer.pos());
            writer.write((s8)1);
            CHECK_EQUAL(19, writer.pos());
            writer.write((u16)2);
            CHECK_EQUAL(21, writer.pos());
            writer.write((s16)3);
            CHECK_EQUAL(23, writer.pos());
            writer.write((u32)4);
            CHECK_EQUAL(27, writer.pos());
            writer.write((s32)5);
            CHECK_EQUAL(31, writer.pos());
            writer.write((u64)6);
            CHECK_EQUAL(39, writer.pos());
            writer.write((s64)7);
            CHECK_EQUAL(47, writer.pos());
            writer.write((f32)8.0);
            CHECK_EQUAL(51, writer.pos());
            writer.write((f64)9.0);
            CHECK_EQUAL(59, writer.pos());

            const char* cctext = "this is the buffer";
            cbuffer_t   text((const u8*)cctext, (const u8*)cctext + 18);

            buffer_t bytes(s_data1, s_data1 + 32);
            binary_writer_t bytes_writer = bytes.writer();
            bytes_writer.write_data(text);
            bytes = bytes_writer.get_current_buffer();
            writer.write_data(cbuffer_t(bytes));
            writer.write_data(text);

            buffer = writer.get_current_buffer();
            binary_reader_t reader = buffer.reader();

            bool the_bool;
            u8   the_u8;
            s8   the_s8;
            u16  the_u16;
            s16  the_s16;
            u32  the_u32;
            s32  the_s32;
            u64  the_u64;
            s64  the_s64;
            f32  the_f32;
            f64  the_f64;

            CHECK_EQUAL(0, reader.skip(16));
            CHECK_EQUAL(16, reader.pos());
            reader.read(the_bool);
            CHECK_EQUAL(17, reader.pos());
            reader.read(the_u8);
            CHECK_EQUAL(18, reader.pos());
            reader.read(the_s8);
            CHECK_EQUAL(19, reader.pos());
            reader.read(the_u16);
            CHECK_EQUAL(21, reader.pos());
            reader.read(the_s16);
            CHECK_EQUAL(23, reader.pos());
            reader.read(the_u32);
            CHECK_EQUAL(27, reader.pos());
            reader.read(the_s32);
            CHECK_EQUAL(31, reader.pos());
            reader.read(the_u64);
            CHECK_EQUAL(39, reader.pos());
            reader.read(the_s64);
            CHECK_EQUAL(47, reader.pos());
            reader.read(the_f32);
            CHECK_EQUAL(51, reader.pos());
            reader.read(the_f64);
            CHECK_EQUAL(59, reader.pos());

            CHECK_EQUAL(false, the_bool);
            CHECK_EQUAL(1, the_u8);
            CHECK_EQUAL(1, the_s8);
            CHECK_EQUAL(2, the_u16);
            CHECK_EQUAL(3, the_s16);
            CHECK_EQUAL((u32)4, the_u32);
            CHECK_EQUAL(5, the_s32);
            CHECK_EQUAL((u64)6, the_u64);
            CHECK_EQUAL(7, the_s64);
            CHECK_EQUAL(8.0, the_f32);
            CHECK_EQUAL(9.0, the_f64);

            s32          len = ascii::strlen(cctext);
            buffer_t     rdatalen(s_data2, s_data2 + len, s_data2 + 32);
            reader.read_data(rdatalen);
            CHECK_EQUAL(rdatalen.size(), len);
            CHECK(cbuffer_t(rdatalen) == text);

            cbuffer_t rviewdata;
            reader.view_data(len, rviewdata);
            CHECK_EQUAL(rviewdata.size(), len);
            CHECK(rviewdata == text);
        }

        UNITTEST_TEST(writer_uses_capacity_and_returns_written_view)
        {
            u8 data[4] = { 1, 0, 0, 0 };
            buffer_t buffer(data, data + 1, data + 4);
            binary_writer_t writer = buffer.writer();
            CHECK_EQUAL(1, writer.pos());
            CHECK_EQUAL(4, writer.length());
            CHECK_EQUAL(3, writer.remain());
            writer.write((u16)0x0302);
            buffer_t written = writer.get_current_buffer();
            CHECK_EQUAL(1, buffer.size());
            CHECK_EQUAL(3, written.size());
            CHECK_EQUAL(4, written.cap());
            CHECK_EQUAL(1, data[0]);
            CHECK_EQUAL(2, data[1]);
            CHECK_EQUAL(3, data[2]);
            CHECK_FALSE(writer.can_write(2));
            CHECK_FALSE(writer.can_write(-1));
            CHECK_FALSE(writer.seek(-4));
            CHECK_EQUAL(3, writer.pos());
            writer.write((u8)4);
            CHECK(writer.at_end());
            writer.write((u8)9);
            CHECK_EQUAL(4, data[3]);
            CHECK_EQUAL(4, writer.get_full_buffer().size());

            binary_writer_t append = written.writer();
            append.write((u8)5);
            CHECK_EQUAL(4, append.get_current_buffer().size());
            CHECK_EQUAL(5, data[3]);
        }

        UNITTEST_TEST(buffer_views_compare_and_slice_used_bytes)
        {
            u8 data[] = { 1, 2, 3, 10 };
            u8 equal[] = { 1, 2, 3, 20 };
            buffer_t empty(data, data + 3);
            buffer_t empty_other(equal, equal + 3);
            CHECK(empty == empty_other);
            CHECK(cbuffer_t() == cbuffer_t());
            buffer_t full(data, data + 3, data + 3);
            cbuffer_t const_full(equal, equal + 3);
            CHECK(full == const_full);
            buffer_t slice = full(1, 3);
            cbuffer_t const_slice = const_full(1, 3);
            CHECK_EQUAL(2, slice.size());
            CHECK_EQUAL(2, slice.cap());
            CHECK(slice == const_slice);
            CHECK_EQUAL(2, slice.data()[0]);
            equal[2] = 4;
            CHECK(full < const_full);
        }

        UNITTEST_TEST(reader_reset_and_length_prefixed_buffer)
        {
            u8 source[8] = {};
            binary_writer_t writer(source, source + 8);
            u8 payload[] = { 7, 8, 9 };
            writer.write_buffer(cbuffer_t(payload, payload + 3));
            binary_reader_t reader = writer.get_current_buffer().reader();
            u8 destination[5] = {};
            buffer_t target(destination, destination + 5);
            reader.read_buffer(target);
            CHECK_EQUAL(3, target.size());
            CHECK(target == cbuffer_t(payload, payload + 3));
            CHECK(reader.at_end());
            reader.reset();
            CHECK_EQUAL(0, reader.pos());
            CHECK_EQUAL((u32)3, reader.read_u32());

            reader.reset();
            u8 small[2] = { 1, 2 };
            buffer_t insufficient(small, small + 2, small + 2);
            reader.read_buffer(insufficient);
            CHECK_EQUAL(4, reader.pos());
            CHECK_EQUAL(2, insufficient.size());
            CHECK_EQUAL(1, small[0]);
            CHECK_EQUAL(2, small[1]);
        }

        UNITTEST_TEST(writer_reserved_range_has_its_own_capacity)
        {
            u8 data[8] = {};
            binary_writer_t writer(data, data + 8);
            binary_writer_t reserved = writer.reserve(2);
            CHECK_EQUAL(2, writer.pos());
            reserved.write((u16)0x1234);
            CHECK(reserved.at_end());
            CHECK_EQUAL(0x34, data[0]);
            CHECK_EQUAL(0x12, data[1]);
            binary_writer_t range = writer.range(1, 3);
            range.write((u16)0x5678);
            CHECK(range.at_end());
            CHECK_EQUAL(0x78, data[3]);
            CHECK_EQUAL(0x56, data[4]);
            CHECK_EQUAL(2, writer.pos());
        }
    }
}
UNITTEST_SUITE_END
