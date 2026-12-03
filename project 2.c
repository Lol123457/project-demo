#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <mysql.h>

#define MAX_QUERY_LEN 4096


char *trim(char *str) {
    char *end;

    while (isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') {
        return str;
    }

    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        end--;
    }
    end[1] = '\0';
    return str;
}


int is_exit_command(const char *str) {
    const char *target = "exit";
    while (*str && *target) {
        if (tolower((unsigned char)*str) != *target) {
            return 0;
        }
        str++;
        target++;
    }
    return (*str == '\0' && *target == '\0');
}

MYSQL *connect_to_database(void) {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "Error: mysql_init() failed.\n");
        return NULL;
    }

    if (mysql_real_connect(conn, "localhost", "root", "220606", "devmalya_db", 3306, NULL, 0) == NULL) {
        fprintf(stderr, "Error while connecting to MySQL: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }

  
    mysql_autocommit(conn, 0);
    printf("Successfully connected to MySQL database.\n");
    return conn;
}

void display_results(MYSQL_RES *res) {
    my_ulonglong num_rows = mysql_num_rows(res);
    if (num_rows == 0) {
        printf("No records found.\n");
        return;
    }

    unsigned int num_fields = mysql_num_fields(res);
    MYSQL_FIELD *fields = mysql_fetch_fields(res);

    printf("\n--------------------------------------------------------------------------------\n");
    for (unsigned int i = 0; i < num_fields; i++) {
        printf("%s", fields[i].name);
        if (i < num_fields - 1) {
            printf(" | ");
        }
    }
    printf("\n--------------------------------------------------------------------------------\n");

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        for (unsigned int i = 0; i < num_fields; i++) {
            printf("%s", row[i] ? row[i] : "NULL");
            if (i < num_fields - 1) {
                printf(" | ");
            }
        }
        printf("\n");
    }

    printf("--------------------------------------------------------------------------------\n");
    printf("Total records: %llu\n", (unsigned long long)num_rows);
}

int main(void) {
    MYSQL *conn = connect_to_database();
    if (conn == NULL) {
        return 1;
    }

    char buffer[MAX_QUERY_LEN];

    printf("\n===== SQL QUERY EXECUTOR =====\n");
    printf("Enter an SQL query to execute.\n");
    printf("Type 'exit' to close the program.\n\n");

    while (1) {
        printf("SQL> ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            break;
        }

        char *query = trim(buffer);

        if (is_exit_command(query)) {
            printf("Exiting program...\n");
            break;
        }

        if (*query == '\0') {
            printf("Please enter a query.\n");
            continue;
        }

        if (mysql_query(conn, query) != 0) {
            fprintf(stderr, "SQL Error: %s\n", mysql_error(conn));
            mysql_rollback(conn);
            continue;
        }

        MYSQL_RES *res = mysql_store_result(conn);
        if (res != NULL) {
            /* SELECT, SHOW, DESCRIBE, etc. */
            display_results(res);
            mysql_free_result(res);
        } else if (mysql_field_count(conn) == 0) {
            /* INSERT, UPDATE, DELETE, CREATE, etc. */
            mysql_commit(conn);
            printf("Query executed successfully.\n");
            printf("Rows affected: %llu\n", (unsigned long long)mysql_affected_rows(conn));
        } else {
            fprintf(stderr, "SQL Error: %s\n", mysql_error(conn));
            mysql_rollback(conn);
        }
    }

    mysql_close(conn);
    printf("Database connection closed.\n");
    return 0;
}