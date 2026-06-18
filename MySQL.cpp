#include <stdlib.h>
#include <iostream>
#include "mysql_connection.h"
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
using namespace std;
const string server = "tcp://127.0.0.1:3306";
const string username = "root";
const string password = "";

void insertPublisher(sql::Connection* con, string name, string email) {
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement("INSERT INTO Publishers (Name, ContactEmail) VALUES (?, ?)");
        pstmt->setString(1, name);
        pstmt->setString(2, email);
        pstmt->execute();
        delete pstmt;
        cout << "[SUCCESS] Publisher '" << name << "' inserted into database.\n";
    }
    catch (sql::SQLException& e) {
        cout << "[ERROR] Insert failed: " << e.what() << endl;
    }
}

void updateInventory(sql::Connection* con, int bookId, int newQuantity) {
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement("UPDATE Inventory SET QuantityAvailable = ? WHERE BookID = ?");
        pstmt->setInt(1, newQuantity);
        pstmt->setInt(2, bookId);

        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0) cout << "[SUCCESS] Inventory updated for Book ID: " << bookId << ".\n";
        else cout << "[WARNING] No book found with ID: " << bookId << ".\n";
    }
    catch (sql::SQLException& e) {
        cout << "[ERROR] Update failed: " << e.what() << endl;
    }
}

void deleteBook(sql::Connection* con, int bookId) {
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement("DELETE FROM Books WHERE BookID = ?");
        pstmt->setInt(1, bookId);
        int rows = pstmt->executeUpdate();
        delete pstmt;

        if (rows > 0) cout << "[SUCCESS] Book " << bookId << " deleted. (Inventory and Author links cascaded automatically).\n";
        else cout << "[WARNING] No book found with ID: " << bookId << ".\n";
    }
    catch (sql::SQLException& e) {
        cout << "[ERROR] Delete failed: " << e.what() << endl;
    }
}

void searchBookByTitle(sql::Connection* con, string keyword) {
    try {
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT b.BookID, b.Title, p.Name AS Publisher, i.QuantityAvailable "
            "FROM Books b "
            "LEFT JOIN Publishers p ON b.PublisherID = p.PublisherID "
            "LEFT JOIN Inventory i ON b.BookID = i.BookID "
            "WHERE b.Title LIKE ?"
        );

        pstmt->setString(1, "%" + keyword + "%");
        sql::ResultSet* res = pstmt->executeQuery();

        cout << "\n--- SEARCH RESULTS FOR '" << keyword << "' ---\n";
        bool found = false;
        while (res->next()) {
            found = true;
            cout << "ID: " << res->getInt("BookID") << " | "
                << "Title: " << res->getString("Title") << " | "
                << "Publisher: " << res->getString("Publisher") << " | "
                << "Stock: " << res->getInt("QuantityAvailable") << "\n";
        }
        if (!found) cout << "No books matched your search.\n";
        cout << "--------------------------------------\n\n";

        delete res;
        delete pstmt;
    }
    catch (sql::SQLException& e) {
        cout << "[ERROR] Search failed: " << e.what() << endl;
    }
}

int main()
{
    sql::Driver* driver;
    sql::Connection* con;
    sql::Statement* stmt = nullptr; 

    try
    {
        driver = get_driver_instance();
        con = driver->connect(server, username, password);
    }
    catch (sql::SQLException e)
    {
        cout << "Could not connect to server. Error message: " << e.what() << endl;
        system("pause");
        exit(1);
    }

    con->setSchema("insertupdatedb");

    try
    {
        stmt = con->createStatement();
        stmt->execute("DROP TABLE IF EXISTS Inventory");
        stmt->execute("DROP TABLE IF EXISTS Book_Authors");
        stmt->execute("DROP TABLE IF EXISTS Books");
        stmt->execute("DROP TABLE IF EXISTS Authors");
        stmt->execute("DROP TABLE IF EXISTS Publishers");
        cout << "Finished dropping tables (if existed)" << endl;

        stmt->execute("CREATE TABLE Publishers("
            "PublisherID INT AUTO_INCREMENT PRIMARY KEY,"
            "Name VARCHAR(255) NOT NULL,"
            "ContactEmail VARCHAR(100)"
            ");");

        stmt->execute("CREATE TABLE Authors("
            "AuthorID INT AUTO_INCREMENT PRIMARY KEY,"
            "FirstName VARCHAR(100) NOT NULL,"
            "LastName VARCHAR(100) NOT NULL"
            ");");

        stmt->execute("CREATE TABLE Books("
            "BookID INT AUTO_INCREMENT PRIMARY KEY,"
            "Title VARCHAR(255) NOT NULL,"
            "PublisherID INT,"
            "FOREIGN KEY(PublisherID) REFERENCES Publishers(PublisherID) ON DELETE SET NULL"
            ");");

        stmt->execute("CREATE TABLE Book_Authors("
            "BookID INT,"
            "AuthorID INT,"
            "PRIMARY KEY(BookID, AuthorID),"
            "FOREIGN KEY(BookID) REFERENCES Books(BookID) ON DELETE CASCADE,"
            "FOREIGN KEY(AuthorID) REFERENCES Authors(AuthorID) ON DELETE CASCADE"
            ");");

        stmt->execute("CREATE TABLE Inventory("
            "InventoryID INT AUTO_INCREMENT PRIMARY KEY,"
            "BookID INT UNIQUE,"
            "QuantityAvailable INT DEFAULT 0,"
            "FOREIGN KEY(BookID) REFERENCES Books(BookID) ON DELETE CASCADE"
            ");");

        cout << "Finished creating tables" << endl;

        insertPublisher(con, "OReilly Media", "contact@oreilly.com");
        insertPublisher(con, "No Starch Press", "info@nostarch.com");

        stmt->execute("INSERT INTO Books (Title, PublisherID) VALUES ('Learning C++', 1)");
        stmt->execute("INSERT INTO Inventory (BookID, QuantityAvailable) VALUES (1, 50)");

        searchBookByTitle(con, "C++");

        updateInventory(con, 1, 45);

        deleteBook(con, 1);
    }
    catch (sql::SQLException& e)
    {
        cout << "SQL Error: " << e.what() << endl;
    }

    delete stmt;
    delete con;
    system("pause");
    return 0;
}