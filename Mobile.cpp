#include "Mobile.h"

#include <iostream>
#include <string>
#include <string_view>
#include "common.h"
#include "InvalidCustomerDetails.h"
#include "InvalidConnectionDetails.h"

Mobile::Mobile(const Customer &customer_info, const std::string_view c_type)
    : Customer(customer_info), _type("NE"), _connection_type(c_type),
      _status("Pending"), _reason("Awaiting Payment") {}

Mobile::Mobile(const Customer &customer_info, const std::string_view c_type, const std::string &m_no)
    : Customer(customer_info), _type("PI"), _connection_type(c_type), _mobile_no(m_no),
      _status("Pending"), _reason("Awaiting Payment")
{
    verify_no();
    verify_upc();
}

void Mobile::verify_no()
{
    std::string otp;
    std::cout << "Enter the OTP sent to " << _mobile_no << ": ";
    std::cin >> otp;
    if (!isNumber(otp))
    {
        throw InvalidCustomerDetails("Invalid OTP!");
    }
    std::cout << "Verified Successfully" << std::endl;
}

void Mobile::generate_crn()
{
    _crn = _type + _connection_type + _aadhaar_no.substr(8) + _pincode.substr(3) + std::to_string(generate_random_no(4));
}

void Mobile::verify_upc()
{
    std::cout << "Enter your UPC Code: ";
    std::cin >> _upc;
    if (_upc.empty())
    {
        throw InvalidConnectionDetails("Rejected! Invalid UPC code");
    }
    std::cout << "Current Operator: ";
    switch (_upc[0])
    {
    case 'V':

        std::cout << "Vodafone Idea\n"
                  << std::endl;
        break;

    case 'G':

        std::cout << "Reliance Jio\n"
                  << std::endl;
        break;

    case 'A':

        std::cout << "Airtel\n"
                  << std::endl;
        break;

    case 'B':

        std::cout << "BSNL\n"
                  << std::endl;
        break;

    case 'M':

        std::cout << "MTNL" << std::endl;
        break;

    default:
        throw InvalidConnectionDetails("Rejected! Invalid UPC code");
    }
}
