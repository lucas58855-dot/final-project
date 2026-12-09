#ifndef STORE_H
#define STORE_H

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#define MAX_PNAME 32
#define MAX_PCID 16
#define MAX_COMMAND 256

typedef struct Import
{
    char P_id[MAX_PCID];
    char name[MAX_PNAME];
    int qty;
    int unit_cost;
    struct Import *next;
} Import;

typedef struct Batch
{
    int B_id;
    int quantity;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product
{
    char P_id[MAX_PCID];
    char name[MAX_PNAME];
    int price;
    int stock;
    int value;
    Batch *head;
    Batch *tail;
    struct Product *next;
} Product;

typedef struct Item
{
    int cost;
    int total;
    int qty;
    Product *product;
    struct Item *next;
} Item;

typedef struct Cart
{
    char C_id[MAX_PCID];
    Item *head;
    Item *tail;
    struct Cart *next;
} Cart;

typedef struct Promo
{
    int active;
    char A[MAX_PCID];
    char B[MAX_PCID];
    int N_A;
    int P;
} Promo;

typedef struct Store
{
    Product *P_head;
    Product *P_tail;
    Cart *C_head;
    Cart *C_tail;
    Promo *promo;
    int next_batch_id;
    int batch_number;
    int product_number;
    int revenue;
    int cogs;
    int gift_cost;
} Store;


int IMPORT(Store *s, char *input); // 0代表可以1代表讀取失敗

int PRICE(Store *s, char *P_id, int price); // 0代表可以1代表沒有商品

void QUERY(Store *s, char *P_id);

void REPORT(Store *s);

int QUIT(Store *s);

int CART(Store *s, char *C_id);

int ADD(Store *s, char *C_id, char *P_id, int qty); // 0代表可以1代表沒車2代表沒商品

int CHECKOUT(Store *s, char *C_id); // 0代表可以1代表沒車2代表沒價格3代表stock不夠

int PROMO(Store *s, char *A, int N_A, char *B, int P);

int SAVE(Store *s, char *output); // 0代表可以1代表檔案開不起來

int LOAD(Store *s, char *input); // 0代表可以1代表讀取失敗

void I_Insert(Item **head, Item **tail, Item *new_node);

void C_Insert(Cart **head, Cart **tail, Cart *new_cart);

#endif