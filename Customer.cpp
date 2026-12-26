#include "Customer.h"

#include <iostream>
#include <string>
#include <algorithm>
#include "common.h"
#include "InvalidCustomerDetails.h"

Customer::Customer(const std::string &name, const std::string &pincode, const std::string &aadhaar_no, const std::string &email) : _name(name), _pincode(pincode), _aadhaar_no(aadhaar_no), _email(email)
{
    if (aadhaar_no.size() != 12 || !std::all_of(aadhaar_no.begin(), aadhaar_no.end(), ::isdigit))
    {
        throw InvalidCustomerDetails("Invalid Aadhaar Number!");
    }
    if (pincode.size() != 6 || !std::all_of(pincode.begin(), pincode.end(), ::isdigit))
    {
        throw InvalidCustomerDetails("Invalid Pincode!");
    }
    verify_email();
}

void Customer::verify_email()
{
     std::string otp;
    std::cout << "Enter the OTP sent to " << _email << ": ";
    std::cin >> otp;
    if (!isNumber(otp))
    {
        throw InvalidCustomerDetails("Invalid OTP!");
    }
    std::cout << "Verified Successfully" << std::endl;
}
