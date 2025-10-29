#ifndef INT2025_NUMBER_HPP
#define INT2025_NUMBER_HPP

#include <cstdint>
#include <iostream>

struct int2025_t {
    uint16_t w[127];
};

static_assert(sizeof(int2025_t) <= 254,
              "Size of int2025_t must be no higher than 254 bytes");


int2025_t FromInt(int32_t i);
int2025_t FromString(const char* buff);

int2025_t operator+(const int2025_t& lhs, const int2025_t& rhs);
int2025_t operator-(const int2025_t& lhs, const int2025_t& rhs);
int2025_t operator*(const int2025_t& lhs, const int2025_t& rhs);
int2025_t operator/(const int2025_t& lhs, const int2025_t& rhs);
int2025_t operator%(const int2025_t& lhs, const int2025_t& rhs);

bool operator==(const int2025_t& lhs, const int2025_t& rhs);
bool operator!=(const int2025_t& lhs, const int2025_t& rhs);
bool operator<(const int2025_t& lhs, const int2025_t& rhs);
bool operator>(const int2025_t& lhs, const int2025_t& rhs);
bool operator<=(const int2025_t& lhs, const int2025_t& rhs);
bool operator>=(const int2025_t& lhs, const int2025_t& rhs);

int2025_t operator<<(const int2025_t& value, uint16_t num);
int2025_t operator>>(const int2025_t& value, uint16_t num);

int2025_t& operator+=(int2025_t& lhs, const int2025_t& rhs);
int2025_t& operator-=(int2025_t& lhs, const int2025_t& rhs);
int2025_t& operator*=(int2025_t& lhs, const int2025_t& rhs);
int2025_t& operator/=(int2025_t& lhs, const int2025_t& rhs);

int2025_t& operator++(int2025_t& value);
int2025_t& operator--(int2025_t& value);
int2025_t operator++(int2025_t& value, int);
int2025_t operator--(int2025_t& value, int);

std::ostream& operator<<(std::ostream& stream, const int2025_t& value);

void PrintBin(const int2025_t& value);
void PrintHex(const int2025_t& value);

int Compare(const int2025_t& lhs, const int2025_t& rhs);
void Reverse(int2025_t& value);
bool IsNegative(const int2025_t& value);
int2025_t Abs(const int2025_t& value);
void MaskLastLimb(int2025_t& value);
int2025_t Division(const int2025_t& lhs, const int2025_t& rhs, bool return_remainder);

int2025_t MaxValue();
int2025_t MinValue();

#endif // INT2025_NUMBER_HPP
