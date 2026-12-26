#ifndef CUSTOMER_UTILS_H
#define CUSTOMER_UTILS_H

class Customer;
class Database;
class Payment;

void prompt_customer_details(Customer *&new_customer);
void payment_failure_message(const Customer &new_customer);
void payment_success_message(const Customer &new_customer, Database &db);
bool make_payment(Payment *&pay);

#endif
