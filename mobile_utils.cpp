#include "mobile_utils.h"

#include <iostream>
#include <string>
#include "common.h"
#include "Customer.h"
#include "Mobile.h"
#include "Database.h"
#include "DatabaseError.h"
#include "InvalidCustomerDetails.h"
#include "InvalidConnectionDetails.h"

void new_connection_prepaid(Customer *&new_customer, Database &db)
{
    Mobile *connection = new Mobile(*new_customer, "PR");

    if (db.insert_mobile_connection(connection))
    {
        delete new_customer;
        new_customer = connection;
        return;
    }
    
    delete connection;
    throw DatabaseError("Unable to insert new connection!");
}

void port_in_prepaid(Customer *&new_customer, Database &db)
{
    std::string phone_no;

    std::cout << "Enter your 10 digit phone number: ";
    std::cin >> phone_no;

    if (phone_no.size() != 10 || !isNumber(phone_no))
    {
        throw InvalidCustomerDetails("Invalid Phone Number!");
    }

    if (db.mobile_no_exists(phone_no))
    {
        throw InvalidConnectionDetails("Mobile number is already linked to a CRN!");
    }

    Mobile *connection = new Mobile(*new_customer, "PR", phone_no);

    if (db.insert_mobile_connection(connection))
    {
        delete new_customer;
        new_customer = connection;
        return;
    }
    
    delete connection;
    throw DatabaseError("Unable to insert new connection!");
}

void new_connection_postpaid(Customer *&new_customer, Database &db)
{
    Mobile *connection = new Mobile(*new_customer, "PO");

    if (db.insert_mobile_connection(connection))
    {
        delete new_customer;
        new_customer = connection;
        return;
    }
    
    delete connection;
    throw DatabaseError("Unable to insert new connection!");
}

void port_in_postpaid(Customer *&new_customer, Database &db)
{
    std::string phone_no;

    std::cout << "Enter your 10 digit phone number: ";
    std::cin >> phone_no;

    if (phone_no.size() != 10 || !isNumber(phone_no))
    {
        throw InvalidCustomerDetails("Invalid Phone Number!");
    }

    if (db.mobile_no_exists(phone_no))
    {
        throw InvalidConnectionDetails("Mobile number is already linked to a CRN!");
    }

    Mobile *connection = new Mobile(*new_customer, "PO", phone_no);

    if (db.insert_mobile_connection(connection))
    {
        delete new_customer;
        new_customer = connection;
        return;
    }
    
    delete connection;
    throw DatabaseError("Unable to insert new connection!");
}
