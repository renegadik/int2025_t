#include <cstdint>
#include <iomanip>
#include <iostream>
#include <ostream>

#include "../inc/number.hpp"

const uint8_t kLimbNumber = 127;
const uint16_t kMaxDivChunks = 250;
const uint16_t kTotalBits = 2025;
const uint16_t kFullMask = 0xFFFF;
const uint16_t kZeroMask = 0x0000;
const uint16_t kSignFlagMask = 0x0100;
const uint16_t kMaskLastLimb = 0x01FF;
const uint16_t kHalfFlag = 0x00FF;

int2025_t FromInt(int32_t i) {
    uint16_t lsw = i & kFullMask;
    uint16_t msw = (i >> 16) & kFullMask;

    bool sign_flag = i < 0;

    int2025_t number;

    number.w[0] = lsw;
    number.w[1] = msw;

    for (int i = 2; i < kLimbNumber; ++i)
        number.w[i] = sign_flag ? kFullMask : kZeroMask;

    MaskLastLimb(number);
    return number;
}

int2025_t FromString(const char* buff) {
    bool sign_flag = false;
    if (*buff == '-') {
        sign_flag = true;
        ++buff;
    } 
    else if (*buff == '+') {
        ++buff;
    }

    while (*buff == '0')
        ++buff;

    int2025_t number = {0};

    while (*buff) {
        char ch = *buff++;

        uint16_t digit = ch - '0';

        number = number * FromInt(10);
        number = number + FromInt(digit);
    }

    if (sign_flag)
        Reverse(number);

    return number;
}

int2025_t operator+(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t res;
    uint32_t carry = 0;
    for (int i = 0; i < kLimbNumber; ++i) {
        uint32_t sum = (uint32_t)lhs.w[i] + (uint32_t)rhs.w[i] + carry;
        res.w[i] = (uint16_t)(sum & kFullMask);
        carry = sum >> 16;
    }

    MaskLastLimb(res);
    return res;
}


int2025_t operator-(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t neg_rhs = rhs;
    Reverse(neg_rhs);

    return lhs + neg_rhs;
}

int2025_t operator*(const int2025_t& lhs, const int2025_t& rhs) {
    int2025_t res = {0};
    for (int i = 0; i < kLimbNumber; ++i) {
        uint32_t carry = 0;
        for (int j = 0; j + i < kLimbNumber; ++j) {
            uint32_t sum = (uint32_t)lhs.w[i] * rhs.w[j] + res.w[i + j] + carry;
            res.w[i + j] = (uint16_t)(sum & kFullMask);
            carry = sum >> 16;
        }
    }

    MaskLastLimb(res);
    return res;
}

int2025_t operator/(const int2025_t& lhs, const int2025_t& rhs) {
    return Division(lhs, rhs, 0);
}

bool operator==(const int2025_t& lhs, const int2025_t& rhs) {
    for (int i = 0; i < kLimbNumber; ++i) {
        if (lhs.w[i] != rhs.w[i]) 
            return false;
    }
    return true;
}

bool operator!=(const int2025_t& lhs, const int2025_t& rhs) {
    return !(lhs == rhs);
}

std::ostream& operator<<(std::ostream& stream, const int2025_t& value) {
    int2025_t zero = FromInt(0);
    int2025_t base = FromInt(10'000);

    int2025_t number = value;

    bool sign_flag = IsNegative(number);
    number = Abs(number);

    uint16_t digits[kMaxDivChunks] = {0};
    int digit_count = 0;
    while (number != zero) {
        int2025_t remainder = number % base;
        number /= base;

        uint32_t rem = (uint32_t)remainder.w[0] + ((uint32_t)remainder.w[1] << 16);
        digits[digit_count++] = (uint16_t)(rem % 10'000);
    }

    if (digit_count == 0) {
        stream << "0";
        return stream;
    }

    if (sign_flag)
        std::cout << "-";

    stream << digits[digit_count - 1];

    for (int i = digit_count - 2; i >= 0; --i)
        stream << std::setw(4) << std::setfill('0') << digits[i];

    return stream;
}

int2025_t operator%(const int2025_t& lhs, const int2025_t& rhs) {
    return Division(lhs, rhs, 1);
}

int2025_t operator<<(const int2025_t& value, uint16_t num) {
    if (num == 0)
        return value;

    int2025_t result = value;

    uint16_t limb_shift = num / 16;
    uint16_t bit_shift  = num % 16;

    if (limb_shift > 0) {
        for (int i = kLimbNumber - 1; i >= (int)limb_shift; --i)
            result.w[i] = result.w[i - limb_shift];
        for (int i = 0; i < (uint16_t)limb_shift; ++i)
            result.w[i] = kZeroMask;
    }

    if (bit_shift > 0) {
        uint32_t carry = 0;
        for (int i = 0; i < kLimbNumber; ++i) {
            uint32_t temp = ((uint32_t)result.w[i] << bit_shift) | carry;
            result.w[i] = (uint16_t)(temp & kFullMask);
            carry = temp >> 16;
        }
    }

    MaskLastLimb(result);
    return result;
}

int2025_t operator>>(const int2025_t& value, uint16_t num) {
    if (num == 0)
        return value;

    int2025_t result = value;

    uint16_t limb_shift = num / 16;
    uint16_t bit_shift  = num % 16;

    bool negative = IsNegative(value);

    if (limb_shift > 0) {
        for (int i = 0; i <= kLimbNumber - 1 - (int)limb_shift; ++i) 
            result.w[i] = result.w[i + limb_shift];
        for (int i = kLimbNumber - (uint16_t)limb_shift; i < kLimbNumber; ++i) 
            result.w[i] = negative ? kFullMask : kZeroMask;
    }

    if (bit_shift > 0) {
        uint32_t carry = negative ? ((1u << bit_shift) - 1) : 0;
        for (int i = kLimbNumber - 1; i >= 0; --i) {
            uint32_t cur = result.w[i];
            uint32_t temp = (cur >> bit_shift) | (carry << (16 - bit_shift));
            carry = cur & ((1u << bit_shift) - 1);
            result.w[i] = (uint16_t)(temp & kFullMask);
        }
    }

    MaskLastLimb(result);

    if (negative) 
        result.w[kLimbNumber - 1] |= kSignFlagMask;

    return result;
}


bool operator<(const int2025_t& lhs, const int2025_t& rhs) {
    return Compare(lhs, rhs) < 0;
}

bool operator>(const int2025_t& lhs, const int2025_t& rhs) {
    return Compare(lhs, rhs) > 0;
}

bool operator<=(const int2025_t& lhs, const int2025_t& rhs) {
    return Compare(lhs, rhs) <= 0;
}

bool operator>=(const int2025_t& lhs, const int2025_t& rhs) {
    return Compare(lhs, rhs) >= 0;
}

int2025_t& operator+=(int2025_t& lhs, const int2025_t& rhs) {
    lhs = lhs + rhs;
    return lhs;
}

int2025_t& operator-=(int2025_t& lhs, const int2025_t& rhs) {
    lhs = lhs - rhs;
    return lhs;
}

int2025_t& operator*=(int2025_t& lhs, const int2025_t& rhs) {
    lhs = lhs * rhs;
    return lhs;
}

int2025_t& operator/=(int2025_t& lhs, const int2025_t& rhs) {
    lhs = lhs / rhs;
    return lhs;
}

int2025_t& operator++(int2025_t& value) {
    value = value + FromInt(1);
    return value;
}

int2025_t& operator--(int2025_t& value) {
    value = value - FromInt(1);
    return value;
}

int2025_t operator++(int2025_t& value, int) {
    int2025_t old = value;
    value = value + FromInt(1);
    return old;
}

int2025_t operator--(int2025_t& value, int) {
    int2025_t old = value;
    value = value - FromInt(1);
    return old;
}

void PrintBin(const int2025_t& value) {
    for (int i = kLimbNumber - 1; i >= 0; --i) {
        for (int j = 15; j >= 0; --j) 
            std::cout << ((value.w[i] >> j) & 1);
        std::cout << " ";
    }
    std::cout << std::endl;
}

void PrintHex(const int2025_t& value) {
    bool sign_flag = IsNegative(value);

    int2025_t tmp = value;

    if (sign_flag) {
        tmp = Abs(tmp);
        std::cout << "-";
    }

    std::cout << "0x";

    std::cout << std::hex;

    bool start_stream = false;
    for (int i = kLimbNumber - 1; i >= 0; --i) {
        if (!start_stream) {
            if (tmp.w[i] == 0) 
                continue;

            std::cout << tmp.w[i];
            start_stream = true;
            continue;
        }
        std::cout << std::setw(4) << std::setfill('0') << tmp.w[i];
    }

    if (!start_stream) 
        std::cout << "0";

    std::cout << std::dec;
}

int Compare(const int2025_t& lhs, const int2025_t& rhs) {
    if (lhs == rhs)
        return 0;
    
    bool lhs_sign = IsNegative(lhs);
    bool rhs_sign = IsNegative(rhs);

    if (lhs_sign != rhs_sign) 
        return lhs_sign ? -1 : 1;

    for (int i = kLimbNumber - 1; i >= 0; --i) {
        if (lhs.w[i] > rhs.w[i]) 
            return lhs_sign ? -1 : 1;
        else if (lhs.w[i] < rhs.w[i]) 
            return lhs_sign ? 1 : -1;
    }

    return 0;
}

void Reverse(int2025_t& value) {
    for (int i = 0; i < kLimbNumber; ++i)
        value.w[i] = ~value.w[i];
    
    uint32_t carry = 1;
    for (int i = 0; i < kLimbNumber; ++i) {
        uint32_t temp = (uint32_t)value.w[i] + carry;
        value.w[i] = temp & kFullMask;
        carry = temp >> 16;
    }

    MaskLastLimb(value);
}

bool IsNegative(const int2025_t& value) {
    return (value.w[kLimbNumber - 1] & kSignFlagMask) != 0;
}

int2025_t Abs(const int2025_t& value) {
    if (IsNegative(value)) {
        int2025_t temp = value;
        Reverse(temp);
        return temp;
    }
    return value;
}

void MaskLastLimb(int2025_t& value) {
    value.w[kLimbNumber - 1] &= kMaskLastLimb;
}

int2025_t Division(const int2025_t& lhs, const int2025_t& rhs, bool return_remainder) {
    int2025_t zero = FromInt(0);
    int2025_t one  = FromInt(1);

    if (rhs == zero) 
        return zero;
    
    if (!return_remainder) {
        if (rhs == one) 
            return lhs;
        else if (rhs == lhs) 
            return one;
    }

    bool lhs_sign = IsNegative(lhs);
    bool rhs_sign = IsNegative(rhs);
    bool result_sign = lhs_sign ^ rhs_sign;

    int2025_t dividend = Abs(lhs);
    int2025_t divisor  = Abs(rhs);

    int2025_t result = FromInt(0);
    int2025_t remainder = FromInt(0);

    for (int i = kTotalBits - 1; i >= 0; --i) {
        remainder = remainder << 1;

        int limb_i = i / 16;
        int bit_i  = i % 16;

        if ((dividend.w[limb_i] >> bit_i) & 1u)
            remainder.w[0] |= 1u;

        if (remainder >= divisor) {
            remainder -= divisor;

            int res_limb = i / 16;
            int res_bit  = i % 16;
            result.w[res_limb] |= (uint16_t)(1u << res_bit);
        }
    }

    if (return_remainder) {
        if (lhs_sign) 
            Reverse(remainder);
        
        MaskLastLimb(remainder);
        return remainder;
    }

    if (result_sign) 
        Reverse(result);

    MaskLastLimb(result);
    return result;
}

int2025_t MaxValue() {
    int2025_t value;
    for (int i = 0; i < kLimbNumber; ++i) 
        value.w[i] = kFullMask;

    value.w[kLimbNumber - 1] &= kHalfFlag;
    return value;
}

int2025_t MinValue() {
    int2025_t value = {0};
    value.w[kLimbNumber - 1] = kSignFlagMask;
    return value;
}