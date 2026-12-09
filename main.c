#include "store.h"
#include <stdio.h>

static Store *CreateStore(void);

int main(void)
{
    Store *s = CreateStore();
    if (s == NULL) return 1;

    char instruction[MAX_COMMAND];
    while (fgets(instruction, sizeof(instruction), stdin) != NULL)
    {
        char string[MAX_COMMAND];
        if (sscanf(instruction, "%s", string) != 1) break;

        if (strcmp(string, "IMPORT") == 0)
        {
            char input[MAX_COMMAND];
            if (sscanf(instruction, "%*s %s", input) != 1) break;

            int batch_number = s->batch_number;
            int state = IMPORT(s, input);
            if (state == 0) printf("OK IMPORT %d\n", s->batch_number - batch_number);
            else if (state == 1) printf("ERR FILE_OPEN\n");
        }
        else if (strcmp(string, "PRICE") == 0)
        {
            char P_id[MAX_PCID];
            int price = 0;
            if (sscanf(instruction, "%*s %s %d", P_id, &price) != 2) break;

            int state = PRICE(s, P_id, price);
            if (state == 0) printf("OK PRICE %s %d\n", P_id, price);
            else if (state == 1) printf("ERR NO_PRODUCT\n");
        }
        else if (strcmp(string, "PROMO") == 0)
        {
            char A[MAX_PCID], B[MAX_PCID];
            int N, P;
            if (sscanf(instruction, "%*s %s %d %s %d", A, &N, B, &P) != 4) break;

            int state = PROMO(s, A,  N, B, P);
            if (state == 0) printf("OK PROMO\n");
        }
        else if (strcmp(string, "CART") == 0)
        {
            char C_id[MAX_PCID];
            if (sscanf(instruction, "%*s %s", C_id) != 1) break;

            int state = CART(s, C_id);
            if (state == 0) printf("OK CART %s\n", C_id);
        }
        else if (strcmp(string, "ADD") == 0)
        {
            char C_id[MAX_PCID], P_id[MAX_PCID];
            int qty;
            if (sscanf(instruction, "%*s %s %s %d", C_id, P_id, &qty) != 3) break;

            int state = ADD(s, C_id, P_id, qty);
            if (state == 1) printf("ERR NO_CART\n");
            else if (state == 2) printf("ERR NO_PRODUCT\n");
        }
        else if (strcmp(string, "CHECKOUT") == 0)
        {
            char C_id[MAX_PCID];
            if (sscanf(instruction, "%*s %s", C_id) != 1) break;

            int state = CHECKOUT(s, C_id);
            // state == 0會直接輸出收據
            if (state == 1) printf("ERR NO_CART\n");
            else if (state == 2) printf("ERR NO_PRICE\n");
            // state == 3情況比較複雜，直接在函式處理了
        }
        else if (strcmp(string, "QUERY") == 0)
        {
            char P_id[MAX_PCID];
            if (sscanf(instruction, "%*s %s", P_id) != 1) break;

            QUERY(s, P_id);
        }
        else if (strcmp(string, "REPORT") == 0)
        {
            REPORT(s);
        }
        else if (strcmp(string, "SAVE") == 0)
        {
            char output[MAX_COMMAND];
            if (sscanf(instruction, "%*s %s", output) != 1) break;

            int state = SAVE(s, output);
            if (state == 0) printf("OK SAVE\n");
            if (state == 1) printf("ERR FILE_OPEN\n");
        }
        else if (strcmp(string, "LOAD") == 0)
        {
            char input[MAX_COMMAND];
            if (sscanf(instruction, "%*s %s", input) != 1) break;

            int state = LOAD(s, input);
            if (state == 0) printf("OK LOAD\n");
            else if (state == 1) printf("ERR FILE_OPEN\n");
        }
        else if (strcmp(string, "QUIT") == 0)
        {
            int state = QUIT(s);
            s = NULL;
            if (state == 0) printf("BYE\n");
            return 0;
        }
    }

    // 如果s不是空的說明還沒操作完就跳出來了
    if (s != NULL)
    {
        QUIT(s);
        s = NULL;
    }

    return 0;
}

static Store *CreateStore(void)
{
    Store *s = malloc(sizeof(Store));
    if (s == NULL) return NULL;

    s->C_head = s->C_tail = NULL;
    s->P_head = s->P_tail = NULL;
    s->promo = malloc(sizeof(Promo));
    s->promo->active = 0;
    s->batch_number = s->cogs = s->gift_cost = s->product_number = s->revenue = 0;
    s->next_batch_id = 1;

    return s;
}