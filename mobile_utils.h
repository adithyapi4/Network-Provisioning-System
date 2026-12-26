#ifndef MOBILE_UTILS_H
#define MOBILE_UTILS_H

class Database;
class Customer;

void new_connection_prepaid(Customer *&new_customer, Database &db);
void port_in_prepaid(Customer *&new_customer, Database &db);
void new_connection_postpaid(Customer *&new_customer, Database &db);
void port_in_postpaid(Customer *&new_customer, Database &db);

#endif
