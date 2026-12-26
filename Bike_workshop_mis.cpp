#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iomanip>

using namespace std;

//SEervie packake
const int SERVICE_COUNT = 4;

const string serviceNames[SERVICE_COUNT] =
{
    "Inspection",
    "Brake service",
    "Gear adjustment",
    "Wheel truing"
};

const int servicePrices[SERVICE_COUNT] =
{
    4900, 3500, 2900, 2500
};

const int REPAIR_BAYS = 4;

class CustomerList;
class RepairOrderList;

void createRepairOrder(
    CustomerList& customers,
    RepairOrderList& orders
);

void registerCustomer(CustomerList& customers);

//Customer class
class Customer
{
private:
    string firstName;
    string lastName;
    string street;
    string houseNumber;
    string postalCode;
    string city;
    int birthYear;
    string phoneNumber;
    string customerNumber;

    //allow the input and output operators to access customer data
    friend istream& operator>>(istream& in, Customer& customer);
    friend ostream& operator<<(ostream& out, const Customer& customer);

    //allow the customer and repair lists to access customer data
    friend class CustomerList;
    friend class RepairOrderList;

    // Allow the createRepairOrder function to access customer data
    friend void createRepairOrder(CustomerList& customers, RepairOrderList& orders);

    // Allow registerCustomer to access the customer number
    // when undoing registration after a failed file save.
    friend void registerCustomer(CustomerList& customers);
};


// Overload >> for customer input with field-by-field validation
istream& operator>>(istream& in, Customer& customer)
{
    // Read text fields and repeat until valid.
    auto readText = [&](const string& prompt, string& field)
    {
        while (true)
        {
            cout << prompt;
            getline(in, field);

            if (field.empty())
            {
                cout << "This field cannot be empty. Please try again."
                     << endl;
                continue;
            }

            // The character | is used as a separator in the data files.
            if (field.find('|') != string::npos)
            {
                cout << "The character | is not allowed. Please try again."
                     << endl;
                continue;
            }

            break;
        }
    };

    readText("First name: ", customer.firstName);
    readText("Last name: ", customer.lastName);
    readText("Street: ", customer.street);
    readText("House number: ", customer.houseNumber);
    readText("Postal code: ", customer.postalCode);
    readText("City: ", customer.city);

    // Validate the year of birth.
    string yearInput;

    while (true)
    {
        cout << "Year of birth: ";
        getline(in, yearInput);

        stringstream yearStream(yearInput);
        char extraCharacter;

        if ((yearStream >> customer.birthYear) &&
            !(yearStream >> extraCharacter) &&
            customer.birthYear >= 1 &&
            customer.birthYear <= 2026)
        {
            break;
        }

        cout << "Invalid year. Enter a whole number between 1 and 2026."
             << endl;
    }

    readText("Phone number: ", customer.phoneNumber);
    readText("Unique customer number: ", customer.customerNumber);

    return in;
}

// Overload << for customer output
ostream& operator<<(ostream& out, const Customer& customer)
{
    out << "Customer number: " << customer.customerNumber << endl;
    out << "Name: " << customer.firstName
        << " " << customer.lastName << endl;
    out << "Address: " << customer.street << " "
        << customer.houseNumber << ", "
        << customer.postalCode << " "
        << customer.city << endl;
    out << "Year of birth: " << customer.birthYear << endl;
    out << "Phone number: " << customer.phoneNumber << endl;

    return out;
}

// Customer linked list

struct CustomerNode
{
    Customer data;
    CustomerNode* next;

    CustomerNode(const Customer& customer)
        : data(customer), next(nullptr)
    {
    }
};

class CustomerList
{
private:
    CustomerNode* head;

public:
    CustomerList()
    {
        head = nullptr;
    }

    // Prevent duplicate customer numbers
    void addCustomer(const Customer& customer, bool showMessage = true)
    {
        if (findCustomer(customer.customerNumber) != nullptr)
        {
            throw runtime_error("Customer number already exists.");
        }

        CustomerNode* newNode = new CustomerNode(customer);

        newNode->next = head;
        head = newNode;

        if (showMessage)
        {
            cout << "---- Customer successfully registered. ---" << endl;
        }
    }


    // Remove a customer by unique number.
    // Used to undo registration if saving to file fails.
    bool removeCustomerByNumber(const string& number)
    {
        CustomerNode* current = head;
        CustomerNode* previous = nullptr;

        while (current != nullptr)
        {
            if (current->data.customerNumber == number)
            {
                if (previous == nullptr)
                {
                    head = current->next;
                }
                else
                {
                    previous->next = current->next;
                }

                delete current;
                return true;
            }

            previous = current;
            current = current->next;
        }

        return false;
    }

    // Find customer by unique number
    Customer* findCustomer(const string& number)
    {
        CustomerNode* current = head;

        while (current != nullptr)
        {
            if (current->data.customerNumber == number)
            {
                return &(current->data);
            }

            current = current->next;
        }

        return nullptr;
    }


    // Save all registered customers to customers.txt
    void saveToFile() const
    {
        ofstream file("customers.txt", ios::out | ios::trunc);

        if (!file.is_open())
        {
            throw runtime_error("Could not open customers data file for writing.");
        }

        CustomerNode* current = head;

        while (current != nullptr)
        {
            const Customer& c = current->data;

            file << c.firstName << "|"
                 << c.lastName << "|"
                 << c.street << "|"
                 << c.houseNumber << "|"
                 << c.postalCode << "|"
                 << c.city << "|"
                 << c.birthYear << "|"
                 << c.phoneNumber << "|"
                 << c.customerNumber << endl;

            current = current->next;
        }

        if (!file.good())
        {
            throw runtime_error("An error occurred while saving customers data file.");
        }
    }

    // Load all previously registered customers from customers.txt
    void loadFromFile()
    {
        ifstream file("customers.txt");

        // Create the file if it does not exist.
        if (!file.is_open())
        {
            ofstream createFile("customers.txt", ios::app);

            if (!createFile.is_open())
            {
                throw runtime_error("Could not create customers data file.");
            }

            return;
        }

        string line;

        while (getline(file, line))
        {
            if (line.empty())
            {
                continue;
            }

            string fields[9];
            stringstream lineStream(line);

            for (int i = 0; i < 8; i++)
            {
                if (!getline(lineStream, fields[i], '|'))
                {
                    throw runtime_error("Invalid customer record in customers data file.");
                }
            }

            if (!getline(lineStream, fields[8]) ||
                fields[8].empty())
            {
                throw runtime_error("Invalid customer record in customers data file.");
            }

            Customer customer;

            customer.firstName = fields[0];
            customer.lastName = fields[1];
            customer.street = fields[2];
            customer.houseNumber = fields[3];
            customer.postalCode = fields[4];
            customer.city = fields[5];

            stringstream yearStream(fields[6]);
            char extraCharacter;

            if (!(yearStream >> customer.birthYear) ||
                (yearStream >> extraCharacter) ||
                customer.birthYear < 1 ||
                customer.birthYear > 2026)
            {
                throw runtime_error("Invalid birth year in customers data file.");
            }

            customer.phoneNumber = fields[7];
            customer.customerNumber = fields[8];

            if (customer.firstName.empty() ||
                customer.lastName.empty() ||
                customer.street.empty() ||
                customer.houseNumber.empty() ||
                customer.postalCode.empty() ||
                customer.city.empty() ||
                customer.phoneNumber.empty() ||
                customer.customerNumber.empty())
            {
                throw runtime_error("Incomplete customer record in customers.txt.");
            }

            // Restore the customer without displaying a registration message.
            addCustomer(customer, false);
        }

        if (file.bad())
        {
            throw runtime_error("Error while reading customers.txt.");
        }
    }

    // Display all registered customers
    void displayCustomers() const
    {
        CustomerNode* current = head;

        if (current == nullptr)
        {
            cout << "No customers registered." << endl;
            return;
        }

        while (current != nullptr)
        {
            cout << "\n------------------------------" << endl;
            cout << current->data;

            current = current->next;
        }
    }

    // Release dynamically allocated customer nodes
    ~CustomerList()
    {
        CustomerNode* current = head;

        while (current != nullptr)
        {
            CustomerNode* temporary = current;
            current = current->next;
            delete temporary;
        }
    }
};

// REPAIR ORDER STRUCTURE

struct RepairOrder
{
    Customer customer;
    int bay;
    int service;
    RepairOrder* next;

    RepairOrder(const Customer& c, int b, int s)
        : customer(c), bay(b), service(s), next(nullptr)
    {
    }
};

// REPAIR ORDER LINKED LIST

class RepairOrderList
{
private:
    RepairOrder* head;

public:
    RepairOrderList()
    {
        head = nullptr;
    }

    // Check whether a customer already has an open order
    bool hasOpenOrder(const string& customerNumber) const
    {
        RepairOrder* current = head;

        while (current != nullptr)
        {
            if (current->customer.customerNumber == customerNumber)
            {
                return true;
            }

            current = current->next;
        }

        return false;
    }

    // Check whether a repair bay is occupied
    bool isBayOccupied(int bay) const
    {
        RepairOrder* current = head;

        while (current != nullptr)
        {
            if (current->bay == bay)
            {
                return true;
            }

            current = current->next;
        }

        return false;
    }

    // Add a new repair order
    void addOrder(const Customer& customer, int bay, int service)
    {
        if (hasOpenOrder(customer.customerNumber))
        {
            throw runtime_error(
                "This customer already has an open repair order."
            );
        }

        if (bay < 1 || bay > REPAIR_BAYS)
        {
            throw invalid_argument("Invalid repair bay.");
        }

        if (isBayOccupied(bay))
        {
            throw runtime_error("This repair bay is already occupied.");
        }

        if (service < 1 || service > SERVICE_COUNT)
        {
            throw invalid_argument("Invalid service package.");
        }

        RepairOrder* newOrder =
            new RepairOrder(customer, bay, service);

        newOrder->next = head;
        head = newOrder;
    }

    // Restore a previously removed repair order.
    void restoreOrder(const Customer& customer, int bay, int service)
    {
        RepairOrder* restoredOrder =
            new RepairOrder(customer, bay, service);

        // Insert the restored order at the beginning of the list.
        restoredOrder->next = head;
        head = restoredOrder;
    }

    // Remove an order using customer number.
    // Optionally return the removed order's details for recovery.
    bool removeByNumber(
        const string& number,
        Customer* removedCustomer = nullptr,
        int* removedBay = nullptr,
        int* removedService = nullptr)
    {
        RepairOrder* current = head;
        RepairOrder* previous = nullptr;

        while (current != nullptr)
        {
            if (current->customer.customerNumber == number)
            {
                // Store the order details before deleting the node.
                if (removedCustomer != nullptr)
                {
                    *removedCustomer = current->customer;
                }

                if (removedBay != nullptr)
                {
                    *removedBay = current->bay;
                }

                if (removedService != nullptr)
                {
                    *removedService = current->service;
                }

                // Update the head if the first node is being removed.
                if (previous == nullptr)
                {
                    head = current->next;
                }
                else
                {
                    // Otherwise, let the previous node skip the current node.
                    previous->next = current->next;
                }

                delete current;
                return true;
            }

            previous = current;
            current = current->next;
        }

        return false;
    }

    // Remove an order using first and last name.
    // Optionally return the removed order's details for recovery.
    bool removeByName(
        const string& firstName,
        const string& lastName,
        Customer* removedCustomer = nullptr,
        int* removedBay = nullptr,
        int* removedService = nullptr)
    {
        RepairOrder* current = head;
        RepairOrder* previous = nullptr;

        RepairOrder* matchingOrder = nullptr;
        RepairOrder* matchingPrevious = nullptr;

        int matches = 0;

        // Search all open orders for the requested name.
        while (current != nullptr)
        {
            if (current->customer.firstName == firstName &&
                current->customer.lastName == lastName)
            {
                matchingOrder = current;
                matchingPrevious = previous;
                matches++;
            }

            previous = current;
            current = current->next;
        }

        if (matches == 0)
        {
            return false;
        }

        if (matches > 1)
        {
            throw runtime_error(
                "More than one open order has this name. "
                "Please use the customer number."
            );
        }

        // Save the order details before deleting the node.
        if (removedCustomer != nullptr)
        {
            *removedCustomer = matchingOrder->customer;
        }

        if (removedBay != nullptr)
        {
            *removedBay = matchingOrder->bay;
        }

        if (removedService != nullptr)
        {
            *removedService = matchingOrder->service;
        }

        // Remove the matching node from the linked list.
        if (matchingPrevious == nullptr)
        {
            head = matchingOrder->next;
        }
        else
        {
            matchingPrevious->next = matchingOrder->next;
        }

        delete matchingOrder;

        return true;
    }

    // Display all open orders and their total value
    void displayOrders() const
    {
        RepairOrder* current = head;
        int totalValue = 0;
        int orderCount = 0;

        if (current == nullptr)
        {
            cout << "\nNo open repair orders." << endl;
            return;
        }

        cout << "\n------- OPEN REPAIR ORDERS -------" << endl;

        while (current != nullptr)
        {
            cout << "\n---------- ORDER " << ++orderCount
                 << " ----------" << endl;

            cout << current->customer;

            cout << "Repair bay: " << current->bay << endl;
            cout << "Service: " << serviceNames[current->service - 1]
                 << endl;

            cout << "Price: EUR "
                 << fixed << setprecision(2)
                 << servicePrices[current->service - 1] / 100.0
                 << endl;

            totalValue += servicePrices[current->service - 1];

            current = current->next;
        }

        cout << "\n----------------------------------------" << endl;
        cout << "Open orders: " << orderCount << endl;

        cout << "Total value of open orders: EUR "
             << fixed << setprecision(2)
             << totalValue / 100.0 << endl;
    }

    // Save all open orders to repairs.txt
    void saveToFile() const
    {
        ofstream file("repairs.txt", ios::out | ios::trunc);

        if (!file.is_open())
        {
            throw runtime_error("Could not open repairs.txt for writing.");
        }

        RepairOrder* current = head;

        while (current != nullptr)
        {
            const Customer& c = current->customer;

            file << c.firstName << "|"
                 << c.lastName << "|"
                 << c.street << "|"
                 << c.houseNumber << "|"
                 << c.postalCode << "|"
                 << c.city << "|"
                 << c.birthYear << "|"
                 << c.phoneNumber << "|"
                 << c.customerNumber << "|"
                 << current->bay << "|"
                 << current->service << endl;

            current = current->next;
        }

        if (!file.good())
        {
            throw runtime_error("An error occurred while saving repairs.txt.");
        }

        cout << "Repair orders saved to repairs.txt." << endl;
    }

    // Load existing open orders from repairs.txt
    void loadFromFile(CustomerList& customers)
    {
        ifstream file("repairs.txt");

        // Create the file if it does not exist
        if (!file.is_open())
        {
            ofstream createFile("repairs.txt", ios::app);

            if (!createFile.is_open())
            {
                throw runtime_error("Could not create repairs.txt.");
            }

            cout << "repairs.txt created. No previous orders found." << endl;
            return;
        }

        string line;

        while (getline(file, line))
        {
            if (line.empty())
            {
                continue;
            }

            string fields[11];
            stringstream lineStream(line);
            string field;
            int fieldCount = 0;

            while (getline(lineStream, field, '|') && fieldCount < 11)
            {
                fields[fieldCount] = field;
                fieldCount++;
            }

            if (fieldCount != 11)
            {
                throw runtime_error("Invalid record found in repairs.txt.");
            }

            Customer customer;

            customer.firstName = fields[0];
            customer.lastName = fields[1];
            customer.street = fields[2];
            customer.houseNumber = fields[3];
            customer.postalCode = fields[4];
            customer.city = fields[5];

            stringstream yearStream(fields[6]);

            if (!(yearStream >> customer.birthYear))
            {
                throw runtime_error("Invalid birth year in repairs.txt.");
            }

            customer.phoneNumber = fields[7];
            customer.customerNumber = fields[8];

            stringstream bayStream(fields[9]);
            stringstream serviceStream(fields[10]);

            int bay;
            int service;

            if (!(bayStream >> bay) || !(serviceStream >> service))
            {
                throw runtime_error("Invalid bay or service in repairs.txt.");
            }

            // Restore customer if not already registered
            if (customers.findCustomer(customer.customerNumber) == nullptr)
            {
                customers.addCustomer(customer, false);
            }

            // Restore the repair order
            addOrder(customer, bay, service);
        }

        if (file.bad())
        {
            throw runtime_error("Error while reading repairs.txt.");
        }
    }

    // Release all dynamically allocated repair orders
    ~RepairOrderList()
    {
        RepairOrder* current = head;

        while (current != nullptr)
        {
            RepairOrder* temporary = current;
            current = current->next;
            delete temporary;
        }
    }
};

// Validate int input
int getIntegerInput(const string& prompt)
{
    string input;
    int value;

    while (true)
    {
        cout << prompt;
        getline(cin, input);

        stringstream inputStream(input);
        char extraCharacter;

        if (inputStream >> value && !(inputStream >> extraCharacter))
        {
            return value;
        }

        cout << "Invalid input. Please enter a whole number." << endl;
    }
}


// Register a new customer and save the updated customer list.
void registerCustomer(CustomerList& customers)
{
    Customer customer;

    cout << "\n------- REGISTER CUSTOMER -------" << endl;

    cin >> customer;

    // Check whether the customer number is already registered.
    while (customers.findCustomer(customer.customerNumber) != nullptr)
    {
        cout << "This customer number already exists. "
             << "Please enter a different number." << endl;

        while (true)
        {
            cout << "Unique customer number: ";
            getline(cin, customer.customerNumber);

            if (customer.customerNumber.empty())
            {
                cout << "Customer number cannot be empty. Please try again."
                     << endl;
                continue;
            }

            if (customer.customerNumber.find('|') != string::npos)
            {
                cout << "The character | is not allowed. Please try again."
                     << endl;
                continue;
            }

            break;
        }
    }

    customers.addCustomer(customer);

    try
    {
        // Save all registered customers.
        customers.saveToFile();
    }
    catch (...)
    {
        // Undo registration if saving fails.
        customers.removeCustomerByNumber(customer.customerNumber);
        throw;
    }
}

// Creat e repair order
void createRepairOrder(CustomerList& customers, RepairOrderList& orders)
{
    string customerNumber;
    Customer* customer = nullptr;

    // Keep asking until a registered customer is found.
    while (customer == nullptr)
    {
        cout << "Enter customer number: ";
        getline(cin, customerNumber);

        customer = customers.findCustomer(customerNumber);

        if (customer == nullptr)
        {
            cout << "Unknown customer number. "
                << "Please try again or register the customer first."
                << endl;
        }
    }

    if (orders.hasOpenOrder(customerNumber))
    {
        throw runtime_error("This customer already has an open repair order.");
    }

    cout << "\nAvailable repair bays:" << endl;

    for (int bay = 1; bay <= REPAIR_BAYS; bay++)
    {
        cout << "Bay " << bay << ": "
             << (orders.isBayOccupied(bay) ? "Occupied" : "Free")
             << endl;
    }

int bay;

while (true)
{
    bay = getIntegerInput("Select repair bay (1-4): ");

    if (bay < 1 || bay > REPAIR_BAYS)
    {
        cout << "Invalid repair bay. Please select a bay between 1 and 4."
             << endl;
        continue;
    }

    if (orders.isBayOccupied(bay))
    {
        cout << "This repair bay is already occupied. "
             << "Please select another bay."
             << endl;
        continue;
    }

    break;
}
    cout << "\nAvailable service packages:" << endl;

    for (int i = 0; i < SERVICE_COUNT; i++)
    {
        cout << i + 1 << ". " << serviceNames[i]
             << " - EUR " << fixed << setprecision(2)
             << servicePrices[i] / 100.0 << endl;
    }

int service;

while (true)
{
    service = getIntegerInput("Select service package (1-4): ");

    if (service < 1 || service > SERVICE_COUNT)
    {
        cout << "Invalid service package. "
             << "Please select a number between 1 and 4."
             << endl;
        continue;
    }

    break;
}
    // Add the order to the linked list
    orders.addOrder(*customer, bay, service);

    try
    {
        // Save the updated list
        orders.saveToFile();
    }
    catch (...)
    {
        // Undo the new order if saving fails
        orders.removeByNumber(customerNumber);
        throw;
    }

    cout << "\nRepair order created successfully." << endl;
}

// Hand back bicycle and close repair order
// Hand back bicycle and close repair order safely.

// Hand back bicycle and close repair order safely.
void handBackBicycle(RepairOrderList& orders)
{
    cout << "\n---------- HAND BACK BICYCLE ----------" << endl;

    int choice;

    // Repeat until a valid search method is selected.
    while (true)
    {
        cout << "\n1. Search by customer number" << endl;
        cout << "2. Search by first and last name" << endl;

        choice = getIntegerInput("Select search method: ");

        if (choice == 1 || choice == 2)
        {
            break;
        }

        cout << "Invalid search method. Please select 1 or 2."
             << endl;
    }

    bool removed = false;

    Customer removedCustomer;
    int removedBay = 0;
    int removedService = 0;

    // Repeat until a matching repair order is found.
    while (!removed)
    {
        if (choice == 1)
        {
            string number;

            cout << "Enter customer number: ";
            getline(cin, number);

            removed = orders.removeByNumber(
                number,
                &removedCustomer,
                &removedBay,
                &removedService
            );
        }
        else
        {
            string firstName;
            string lastName;

            cout << "Enter first name: ";
            getline(cin, firstName);

            cout << "Enter last name: ";
            getline(cin, lastName);

            try
            {
                removed = orders.removeByName(
                    firstName,
                    lastName,
                    &removedCustomer,
                    &removedBay,
                    &removedService
                );
            }
            catch (const exception& error)
            {
                cout << "\nError: " << error.what() << endl;
                return;
            }
        }

        if (!removed)
        {
            cout << "No matching open repair order was found."
                 << " Please try again." << endl;
        }
    }

    try
    {
        // Save the updated list after removing the order.
        orders.saveToFile();
    }
    catch (...)
    {
        // Restore the removed order if saving fails.
        orders.restoreOrder(
            removedCustomer,
            removedBay,
            removedService
        );

        throw;
    }

    cout << "\nBicycle successfully handed back." << endl;
    cout << "The repair order is closed and the repair bay is free." << endl;
}

// MAIN FUNCTION
int main()
{
    CustomerList customers;
    RepairOrderList orders;

    // Load previous repair orders without displaying a success message.
    try
    {
        customers.loadFromFile();
        orders.loadFromFile(customers);
    }
    catch (const exception& error)
    {
        cerr << "\nStartup error: " << error.what() << endl;
        return 1;
    }

    int choice;

    do
    {
        cout << "\n----------------------------------------" << endl;
        cout << "-           MAIN MENU                  -" << endl;
        cout << "----------------------------------------" << endl;

        cout << "1. Register customer" << endl;
        cout << "2. Create repair order" << endl;
        cout << "3. Hand back bicycle" << endl;
        cout << "4. Display open repair orders" << endl;
        cout << "5. Display all customers" << endl;
        cout << "6. Exit program" << endl;

        while (true)
        {
            choice = getIntegerInput("\nSelect an option: ");

            if (choice >= 1 && choice <= 6)
            {
                break;
            }

            cout << "Invalid selection. Please choose a number between 1 and 6."
                << endl;
        }
        try
        {
            switch (choice)
            {
                case 1:
                    registerCustomer(customers);
                    break;

                case 2:
                    createRepairOrder(customers, orders);
                    break;

                case 3:
                    handBackBicycle(orders);
                    break;

                case 4:
                    orders.displayOrders();
                    break;

                case 5:
                    customers.displayCustomers();
                    break;

                case 6:
                    orders.saveToFile();
                    cout << "\nThank you for using Tony's workshop system." << endl;
                    break;
            }
        }
        catch (const exception& error)
        {
            cout << "\nError: " << error.what() << endl;
        }

    } while (choice != 6);

    return 0;
}
