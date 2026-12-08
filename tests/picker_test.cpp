#include "test_util.h"
#include "../src/picker.h"

void TestPickerUtf8() {
    EXPECT(WideFromUtf8("hello") == L"hello", "utf8 -> wide basic");
    EXPECT(WideFromUtf8("").empty(), "empty string -> empty");
    EXPECT(WideFromUtf8(nullptr).empty(), "nullptr -> empty");
    // regression: long query used to overflow the heap buffer by one wchar
    std::string long_in(500, 'x');
    auto w = WideFromUtf8(long_in.c_str());
    EXPECT(w.size() == 500, "long string size preserved");
    EXPECT(w[0] == L'x' && w[499] == L'x', "long string content intact");
    auto w2 = WideFromUtf8((const char*)u8"เลือก");   // เลือก
    EXPECT(w2 == L"เลือก", "thai utf8 -> wide");
}
