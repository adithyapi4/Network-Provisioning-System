# AirConnect: Network Provisioning System
 
A console-based C++ application that simulates how a telecom operator handles new SIM connections and number porting. Data is stored in SQLite.
 
It has two programs that share one database (`airconnect.db`):
 
- **Customer portal:** request a connection and track its status.
- **Provisioner portal:** review, provision or reject requests.
 
> This is a learning project. OTP verification and payment are simulated, and the security measures are not suitable for real data. **Use only made-up Aadhaar numbers, card details and personal information.**
 
## Features
 
**Customer**
 
- New number or port-in, on a prepaid or postpaid connection
- Aadhaar and PIN code format checks, with simulated OTP verification
- UPC-based detection of the current operator for port-ins
- Simulated card payment (Rs. 299), which can be retried later
- Request tracking by CRN (request reference number)
 
**Provisioner**
 
- Login with admin and standard roles
- View pending, rejected and provisioned requests
- Provision a request by assigning an ICCID, or reject it with a reason
- Change password; admins can add provisioners
 
## Requirements
 
- A C++17 compiler
- SQLite 3 development files (`libsqlite3-dev` on Debian and Ubuntu)
 
## Build
 
```bash
g++ -std=c++17 $(ls *.cpp | grep -v main_provisioner) -o airconnect_customer -lsqlite3
g++ -std=c++17 $(ls *.cpp | grep -v main_customer) -o airconnect_provisioner -lsqlite3
```
 
## Run
 
Run both programs from the same folder.
 
```bash
./airconnect_provisioner   # first run creates the admin account
./airconnect_customer
```
 
You will be asked for an encryption key when customer data is first encrypted or decrypted. **Use the same key in both programs**, or stored data will not decrypt correctly.
 
Provisioner passwords need at least 12 characters.
 
## UPC prefixes (port-in)
 
| First letter | Operator |
|---|---|
| `V` | Vodafone Idea |
| `G` | Reliance Jio |
| `A` | Airtel |
| `B` | BSNL |
| `M` | MTNL |
 
## Database
 
| Table | Contents |
|---|---|
| `mobile_connections` | Requests, their status and assigned ICCID. Name, PIN code, Aadhaar number, email and mobile number are stored encrypted |
| `provisioners` | Provisioner IDs, password hashes and admin flag |
 
## Known limitations
 
- XOR encryption and djb2 password hashing are placeholders, not secure choices. They will be replaced after further study of cryptography.
- The CRN includes the last four digits of the Aadhaar number.
- Validation of Aadhaar, email, UPC and ICCID input is basic.
- Mobile number generation needs improvement.
 
## Planned improvements
 
- Stronger encryption and password hashing
- Stricter input validation
- Better exception handling
 