#include "store.h"

void QUERY(Store *s, char *P_id)
{
    Product *ptr = s->P_head;
    while (ptr != NULL)
    {
        if (strcmp(ptr->P_id, P_id) == 0) break;
        ptr = ptr->next;
    }
    if (ptr == NULL)
    {
        printf("ERR NO_PRODUCT\n");
    }
    else
    {
        // 第一行
        if (ptr->price != -1) printf("QUERY %s %s price=%d stock=%d\n", ptr->P_id, ptr->name, ptr->price, ptr->stock);
        else printf("QUERY %s %s price=none stock=%d\n", ptr->P_id, ptr->name, ptr->stock);

        // 第二行
        Batch *ptr_Batch = ptr->head;
        while (ptr_Batch != NULL)
        {
            printf("  #%d qty=%d cost=%d\n", ptr_Batch->B_id, ptr_Batch->quantity, ptr_Batch->unit_cost);
            ptr_Batch = ptr_Batch->next;
        }
    }
}

void REPORT(Store *s)
{
    printf("REPORT\n");
    Product *ptr = s->P_head;
    while (ptr != NULL)
    {
        if (ptr->stock > 0)
        {
            printf("  %s stock=%d value=%d\n", ptr->P_id, ptr->stock, ptr->value);
        }
        ptr = ptr->next;
    }
    printf("REVENUE %d\nCOGS %d\nGIFTCOST %d\nPROFIT %d\n", s->revenue, s->cogs, s->gift_cost, s->revenue - s->cogs - s->gift_cost);
}

int PRICE(Store *s, char *P_id, int price)
{
    // 找對應商品
    Product *ptr = s->P_head;
    while (ptr != NULL)
    {
        if (strcmp(ptr->P_id, P_id) == 0) break;
        ptr = ptr->next;
    }
    // 沒找到
    if (ptr == NULL) return 1;
    // 找到了
    else ptr->price = price;

    return 0;
}

int PROMO(Store *s, char *A, int N_A, char *B, int P)
{
    Promo *promo = s->promo;
    promo->active = 1;
    strcpy(promo->A, A);
    strcpy(promo->B, B);
    promo->N_A = N_A;
    promo->P = P;

    return 0;
}