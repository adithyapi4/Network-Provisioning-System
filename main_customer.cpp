#include <iostream>
#include <string>
#include <limits>
#include "Customer.h"
#include "Payment.h"
#include "Database.h"
#include "customer_utils.h"
#include "mobile_utils.h"
#include "InvalidConnectionDetails.h"
#include "DatabaseError.h"

int main()
{
    Database air_connect_db("airconnect.db");
    Customer *new_customer = nullptr;
    Payment *pay = nullptr;
    bool paid{};
    unsigned int option{};
    std::string crn;

    while (true)
    {
        try
        {
            std::cout << "\n--------Welcome to AirConnect--------\n\n";
            std::cout << "\n1. New connection request\n";
            std::cout << "2. Track existing connection request\n";
            std::cout << "3. Exit\n";
            if (!(std::cin >> option))
            {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid option!\n";
                continue;
            }
            std::cout << std::endl;

            switch (option)
            {
            case 1:
                prompt_customer_details(new_customer);
                std::cout << "\nChoose a connection type: \n";
                std::cout << "1. Prepaid\n";
                std::cout << "2. Postpaid\n";
                std::cin >> option;

                switch (option)
                {
                case 1:
                    std::cout << "\n1. New Number\n";
                    std::cout << "2. Port In\n";
                    std::cin >> option;
                    std::cout << std::endl;

                    switch (option)
                    {
                    case 1:
                        new_connection_prepaid(new_customer, air_connect_db);
                        paid = make_payment(pay);
                        paid ? payment_success_message(*new_customer, air_connect_db) : payment_failure_message(*new_customer);
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        break;

                    case 2:
                        port_in_prepaid(new_customer, air_connect_db);
                        paid = make_payment(pay);
                        paid ? payment_success_message(*new_customer, air_connect_db) : payment_failure_message(*new_customer);
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        break;

                    default:
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        std::cout << "Invalid Option" << std::endl;
                    }
                    break;

                case 2:
                    std::cout << "\n1. New Number\n";
                    std::cout << "2. Port In\n";
                    std::cin >> option;
                    std::cout << std::endl;

                    switch (option)
                    {
                    case 1:
                        new_connection_postpaid(new_customer, air_connect_db);
                        paid = make_payment(pay);
                        paid ? payment_success_message(*new_customer, air_connect_db) : payment_failure_message(*new_customer);
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        break;

                    case 2:
                        port_in_postpaid(new_customer, air_connect_db);
                        paid = make_payment(pay);
                        paid ? payment_success_message(*new_customer, air_connect_db) : payment_failure_message(*new_customer);
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        break;

                    default:
                        delete pay;
                        pay = nullptr;
                        delete new_customer;
                        new_customer = nullptr;
                        std::cout << "Invalid Option!" << std::endl;
                    }
                    break;

                default:
                    delete pay;
                    pay = nullptr;
                    delete new_customer;
                    new_customer = nullptr;
                    std::cout << "Invalid Option!" << std::endl;
                }
                break;

            case 2:
            {
                std::cout << "Enter your CRN: ";
                std::cin >> crn;

                if (crn.empty())
                {
                    throw InvalidConnectionDetails("Empty CRN not allowed!");
                }

                std::string status;
                std::string reason;
                std::string mobile_no;

                if (air_connect_db.get_connection_details(crn, status, reason, mobile_no))
                {
                    std::cout << "Status: " << status << std::endl;

                    if (status == "Provisioned")
                    {
                        std::cout << "Mobile Number: " << mobile_no << std::endl;
                    }
                    else if (status == "Pending" && reason == "Awaiting Payment")
                    {
                        char choice{};
                        std::cout << "Payment not yet done!" << std::endl;
                        std::cout << "Do you want to retry payment? (Y/N)";
                        std::cin >> choice;

                        if (choice == 'Y' || choice == 'y')
                        {
                            paid = make_payment(pay);
                            if (!paid)
                            {
                                std::cout << "Transaction Failed! Your request will be submitted only upon successful payment\n";
                            }
                            else
                            {
                                if (!air_connect_db.update_reason(crn, ""))
                                {
                                    throw DatabaseError("Unable to update payment details!");
                                }
                                std::cout << "Connection request placed successfully!\n";
                            }
                            std::cin.clear();
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            delete pay;
                            pay = nullptr;
                        }
                        else if (choice != 'N' && choice != 'n')
                        {
                            std::cout << "Invalid Option";
                        }
                    }
                    else if (status == "Rejected")
                    {
                        std::cout << "Reason: " << reason << std::endl;
                    }
                }
                else
                {
                    std::cout << "Invalid CRN!\n";
                }

                break;
            }

            case 3:
                return 0;

            default:
                std::cout << "Invalid Option";
            }
        }
        catch (const char *msg)
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << msg << std::endl;
            delete pay;
            pay = nullptr;
            delete new_customer;
            new_customer = nullptr;
        }
    }

    return 0;
}
