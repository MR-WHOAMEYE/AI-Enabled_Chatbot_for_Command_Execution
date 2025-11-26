#!/usr/bin/env python3

def is_prime(num):
    """Checks if a number is prime."""
    if num <= 1:
        return False
    for i in range(2, int(num**0.5) + 1):
        if (num % i) == 0:
            return False
    return True

print("Prime numbers between 10 and 20:")
for number in range(10, 21): # Range is exclusive of the end, so 21 to include 20
    if is_prime(number):
        print(number)
