import csv
import io
import os
import re
import urllib.request
import mysql.connector
from mysql.connector import Error

DATA_SOURCE = "https://docs.google.com/spreadsheets/d/1EBLASczMxyTvqdn6I9tnQ1Be14nizu-f2UvcRUNvHzw/edit?gid=0#gid=0"


def connect_to_database():
    try:
        connection = mysql.connector.connect(
            host="localhost",
            user="root",
            password="220606",
            database="devmalya_db"
        )
        if connection.is_connected():
            print("Successfully connected to MySQL database.")
            return connection
    except Error as e:
        print("Error while connecting to MySQL:", e)
        return None


def display_results(cursor):
    rows = cursor.fetchall()
    if not rows:
        print("No records found.")
        return

    columns = [column[0] for column in cursor.description]
    print("\n" + "-" * 80)
    print(" | ".join(columns))
    print("-" * 80)
    for row in rows:
        print(" | ".join(str(value) for value in row))
    print("-" * 80)
    print("Total records:", len(rows))


def load_csv_text(source):
    if source.startswith("http"):
        match = re.search(r"/spreadsheets/d/([a-zA-Z0-9-_]+)", source)
        if match:
            csv_url = f"https://docs.google.com/spreadsheets/d/{match.group(1)}/export?format=csv"
        else:
            csv_url = source

        with urllib.request.urlopen(csv_url) as response:
            return response.read().decode("utf-8-sig")
    else:
        file_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), source)
        with open(file_path, "r", encoding="utf-8-sig") as f:
            return f.read()


def sync_menu(connection, cursor):
    print("\nSyncing cafe menu into MySQL...")
    try:
        text = load_csv_text(DATA_SOURCE)
        reader = csv.reader(io.StringIO(text))
        next(reader)  # Skip header row

        cursor.execute("""
            CREATE TABLE IF NOT EXISTS cafe_menu (
                item_id INT AUTO_INCREMENT PRIMARY KEY,
                item_name VARCHAR(100),
                category VARCHAR(50),
                price INT,
                available VARCHAR(10)
            )
        """)
        cursor.execute("TRUNCATE TABLE cafe_menu")

        rows_inserted = 0
        for row in reader:
            if len(row) >= 4 and row[0].strip():
                item_name = row[0].strip()
                category = row[1].strip()
                price = int(re.sub(r"[^\d]", "", row[2]))
                available = row[3].strip()

                cursor.execute(
                    "INSERT INTO cafe_menu (item_name, category, price, available) VALUES (%s, %s, %s, %s)",
                    (item_name, category, price, available)
                )
                rows_inserted += 1

        connection.commit()
        print(f"Synced {rows_inserted} items into table 'cafe_menu'.")

        cursor.execute("SELECT * FROM cafe_menu;")
        display_results(cursor)

    except Exception as e:
        print("Sync failed:", e)
        connection.rollback()


def main():
    connection = connect_to_database()
    if connection is None:
        return

    cursor = connection.cursor()
    sync_menu(connection, cursor)

    print("\n===== LIVE CAFE MENU SQL EXECUTOR =====")
    print("Type 'sync' after editing your spreadsheet to refresh MySQL.")
    print("Type any SQL query, or 'exit' to close.\n")

    while True:
        query = input("SQL> ").strip()

        if query.lower() == "exit":
            print("Exiting program...")
            break

        if query.lower() == "sync":
            sync_menu(connection, cursor)
            continue

        if not query:
            print("Please enter a query.")
            continue

        try:
            cursor.execute(query)
            if cursor.description is not None:
                display_results(cursor)
            else:
                connection.commit()
                print("Query executed successfully.")
                print("Rows affected:", cursor.rowcount)
        except Error as e:
            print("SQL Error:", e)
            connection.rollback()

    cursor.close()
    connection.close()
    print("Database connection closed.")


if __name__ == "__main__":
    main()