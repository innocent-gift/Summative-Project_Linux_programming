#include <stdio.h>
#include <stdlib.h>

/* Global variable (stored in .data) */
double initial_balance = 1000.00;

/* Transaction types: 'D' for Deposit, 'W' for Withdrawal */
typedef struct {
    int id;
    double amount;
    char type;
} Transaction;

/* User-defined function 1: Populate sample transactions */
void populate_transactions(Transaction *tx_list, int count) {
    if (count < 5) return;

    tx_list[0] = (Transaction){101, 500.00, 'D'};
    tx_list[1] = (Transaction){102, 200.00, 'W'};
    tx_list[2] = (Transaction){103, 750.50, 'D'};
    tx_list[3] = (Transaction){104, 120.25, 'W'};
    tx_list[4] = (Transaction){105, 300.00, 'D'};
}

/* User-defined function 2: Process transactions and calculate totals */
void process_transactions(const Transaction *tx_list, int count, double *total_dep, double *total_with) {
    *total_dep = 0.0;
    *total_with = 0.0;

    for (int i = 0; i < count; i++) {
        if (tx_list[i].type == 'D') {
            *total_dep += tx_list[i].amount;
        } else if (tx_list[i].type == 'W') {
            *total_with += tx_list[i].amount;
        }
    }
}

/* User-defined function 3: Display the account summary */
void display_summary(double start_bal, double deposits, double withdrawals) {
    double final_balance = start_bal + deposits - withdrawals;

    printf("=== Bank Account Summary ===\n");
    printf("Initial Balance : $%.2f\n", start_bal);
    printf("Total Deposits  : $%.2f\n", deposits);
    printf("Total Withdrawals : $%.2f\n", withdrawals);
    printf("Final Balance   : $%.2f\n", final_balance);
}

int main(void) {
    int num_transactions = 5;
    double total_deposits = 0.0;
    double total_withdrawals = 0.0;

    /* Dynamically allocate memory on the heap */
    Transaction *transactions = (Transaction *)malloc(num_transactions * sizeof(Transaction));
    if (transactions == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    populate_transactions(transactions, num_transactions);
    process_transactions(transactions, num_transactions, &total_deposits, &total_withdrawals);
    display_summary(initial_balance, total_deposits, total_withdrawals);

    /* Free allocated heap memory */
    free(transactions);
    return 0;
}
