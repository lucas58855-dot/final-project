#include "store.h"

static void D_Insert(Import **head, Import **tail, Import *new_data)
{
    if (*head == NULL)
    {
        *head = new_data;
        *tail = new_data;
    }
    else
    {
        (*tail)->next = new_data;
        *tail = (*tail)->next;
    }
}

static void B_Insert(Batch **list, Batch **tail, Batch *new_node)
{
    if (*list == NULL)
    {
        *list = new_node;
        *tail = *list;
    }
    else
    {
        (*tail)->next = new_node;
        *tail = (*tail)->next;
    }
}

static void P_Insert(Product **list, Product **tail, Product *new_node)
{
    //目標是找到第一個比目標大的然後插前面
    if (*list == NULL)
    {
        *list = new_node;
        *tail = *list;
    }
    else
    {
        Product *curr = *list;
        Product *prev = NULL;
        while (curr != NULL && strcmp(new_node->P_id, curr->P_id) > 0)
        {
            prev = curr;
            curr = curr->next;
        }
        // 沒找到，直接插後面
        if (curr == NULL)
        {
            (*tail)->next = new_node;
            *tail = (*tail)->next;
        }
        else if (curr == *list)
        {
            new_node->next = *list;
            *list = new_node;
        }
        else
        {
            prev->next = new_node;
            new_node->next = curr;
        }
    }
}

void C_Insert(Cart **head, Cart **tail, Cart *new_cart)
{
    if (*head == NULL)
    {
        *head = new_cart;
        *tail = new_cart;
    }
    else
    {
        (*tail)->next = new_cart;
        *tail = (*tail)->next;
    }
}

void I_Insert(Item **head, Item **tail, Item *new_node)
{
    //目標是找到第一個比目標大的然後插前面
    if (*head == NULL)
    {
        *head = new_node;
        *tail = *head;
    }
    else
    {
        Item *curr = *head;
        Item *prev = NULL;
        while (curr != NULL && strcmp(new_node->product->P_id, curr->product->P_id) > 0)
        {
            prev = curr;
            curr = curr->next;
        }
        // 沒找到，直接插後面;找到了，插前面
        if (curr == NULL)
        {
            (*tail)->next = new_node;
            *tail = (*tail)->next;
        }
        else if (curr == *head)
        {
            new_node->next = *head;
            *head = new_node;
        }
        else
        {
            prev->next = new_node;
            new_node->next = curr;
        }
    }
}

static int Data(Import **data, char *input)
{
    FILE *fin = fopen(input, "r");
    if (fin == NULL) return 1;

    Import *head = NULL;
    Import *tail = NULL;
    char Batches[MAX_COMMAND];
    while (fgets(Batches, sizeof(Batches), fin) != NULL)
    {
        Batches[strcspn(Batches, "\r\n")] = '\0';

        // 拆解字串
        char *token1 = strstr(Batches, "###");
        char *token2 = (token1 != NULL) ? strstr(token1 + 3, "@@@") : NULL;
        char *token3 = (token2 != NULL) ? strstr(token2 + 3, "&&&") : NULL;
        if (token1 != NULL && token2!= NULL && token3 != NULL)
        {
            Import *new_data = malloc(sizeof(Import));
            if (new_data == NULL) goto clear_data;

            new_data->next = NULL;
            strncpy(new_data->P_id, Batches, token1 - Batches);
            new_data->P_id[token1 - Batches] = '\0';
            strncpy(new_data->name, token1 + 3, token2 - token1 - 3);
            new_data->name[token2 - token1 - 3] = '\0';
            new_data->qty = atoi(token2 + 3);
            new_data->unit_cost = atoi(token3 + 3);

            D_Insert(&head, &tail, new_data);
        }
        else goto clear_data;
    }

    fclose(fin);
    *data = head;
    return 0;

    clear_data:
        while (head != NULL)
        {
            Import *temp = head->next;
            free(head);
            head = temp;
        }
        fclose(fin);
        return 1;
}

int IMPORT(Store *s, char *input)
{   
    // 確認所有檔案格式無誤，有錯誤就直接跑了
    Import *new_data = NULL;
    int state = Data(&new_data, input);
    if (state == 1) goto clear_data;

    Import *ptr_data = new_data;
    while (ptr_data != NULL)
    {
        // 建立Batch
        Batch *new_batch = malloc(sizeof(Batch));
        if (new_batch == NULL) goto clear_data;

        new_batch->B_id = s->next_batch_id++;
        new_batch->next = NULL;
        new_batch->quantity = ptr_data->qty;
        new_batch->unit_cost = ptr_data->unit_cost;
        s->batch_number++;

        char P_id[MAX_PCID];
        strcpy(P_id, ptr_data->P_id);

        //檢查是否有product
        Product *ptr = s->P_head;
        while (ptr != NULL)
        {
            if (strcmp(ptr->P_id, P_id) == 0) break;
            ptr = ptr->next;
        }
        // 沒找到喔，新產品建起來加入商店，但要依著ID建
        if (ptr == NULL)
        {
            Product *new_product = malloc(sizeof(Product));
            if (new_product == NULL) goto clear_data;

            strcpy(new_product->name, ptr_data->name);
            strcpy(new_product->P_id, ptr_data->P_id);
            new_product->price = -1;
            new_product->head = new_product->tail  = NULL;
            new_product->next = NULL;
            new_product->stock = new_batch->quantity;
            new_product->value = new_batch->quantity * new_batch->unit_cost;

            B_Insert(&new_product->head, &new_product->tail, new_batch);
            P_Insert(&s->P_head, &s->P_tail, new_product);

            s->product_number++;
        }
        // 找到了就直接加
        else
        {
            B_Insert(&ptr->head, &ptr->tail, new_batch);
            ptr->stock += new_batch->quantity;
            ptr->value += new_batch->quantity * new_batch->unit_cost;
        }
        ptr_data = ptr_data->next;
    }

    return 0;

    clear_data:
        while (new_data != NULL)
        {
            Import *temp = new_data->next;
            free(new_data);
            new_data = temp;
        }
        return 1;
}

static void Free_Batch(Batch *ptr_batch)
{
    while (ptr_batch != NULL)
    {
        Batch *temp = ptr_batch->next;
        free(ptr_batch);
        ptr_batch = temp;
    }
}

static void Free_Product(Product *ptr_product)
{
    while (ptr_product != NULL)
    {
        Product *temp = ptr_product->next;
        Free_Batch(ptr_product->head);
        free(ptr_product);
        ptr_product = temp;
    }
}

static void Free_Item(Item *ptr_item)
{
    while (ptr_item != NULL)
    {
        Item *temp = ptr_item->next;
        free(ptr_item);
        ptr_item = temp;
    }
}

static void Free_Cart(Cart *ptr_cart)
{
    while (ptr_cart != NULL)
    {
        Cart *temp = ptr_cart->next;
        Free_Item(ptr_cart->head);
        free(ptr_cart);
        ptr_cart = temp;
    }
}

int QUIT(Store *s)
{
    Free_Product(s->P_head);
    Free_Cart(s->C_head);
    free(s->promo);
    free(s);

    return 0;
}

int SAVE(Store *s, char *output)
{
    // next batch
    FILE *fout = fopen(output, "w");
    if (fout == NULL) return 1;

    fprintf(fout, "NEXT_BATCH %d\n", s->next_batch_id);

    // products
    fprintf(fout, "PRODUCTS %d\n", s->product_number);
    Product *ptr_product = s->P_head;
    while (ptr_product != NULL)
    {
        fprintf(fout, "%s %d\n%s\n", ptr_product->P_id, ptr_product->price, ptr_product->name);
        ptr_product = ptr_product->next;
    }

    // promotion
    if (s->promo->active == 1)
    {
        fprintf(fout, "PROMO 1\n");
        fprintf(fout, "%s %d %s %d\n", s->promo->A, s->promo->N_A, s->promo->B, s->promo->P);
    }
    else fprintf(fout, "PROMO %d\n", s->promo->active);

    // totals
    fprintf(fout, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    // batches
    fprintf(fout, "BATCHES %d\n", s->batch_number);
    ptr_product = s->P_head;
    while (ptr_product != NULL)
    {
        Batch *ptr_batch = ptr_product->head;
        while (ptr_batch != NULL)
        {
            fprintf(fout, "%s %d %d %d\n", ptr_product->P_id, ptr_batch->B_id, ptr_batch->quantity, ptr_batch->unit_cost);
            ptr_batch = ptr_batch->next;
        }
        ptr_product = ptr_product->next;
    }

    fclose(fout);
    return 0;
}

// 跟quit很像，但是store不用free，將細項歸零就好
static Store *Clear_system(Store *s)
{
    Free_Product(s->P_head);
    s->P_head = s->P_tail = NULL;
    Free_Cart(s->C_head);
    s->C_head = s->C_tail = NULL;
    free(s->promo);
    s->promo = NULL;
    s->batch_number = s->cogs = s->gift_cost = s->next_batch_id = s->product_number = s->revenue = 0;

    return s;
}

static int Import_New_Data(Store *s, char *input)
{
    FILE *fin = fopen(input, "r");
    if (fin == NULL) return 1;
    
    s = Clear_system(s);

    char string[MAX_COMMAND];

    // next id
    if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

    string[strcspn(string, "\r\n")] = '\0';
    if (sscanf(string, "NEXT_BATCH %d", &s->next_batch_id) != 1) goto close_file;

    // product
    if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

    string[strcspn(string, "\r\n")] = '\0';
    if(sscanf(string, "PRODUCTS %d", &s->product_number) != 1) goto close_file;

    for (int i = 0; i < s->product_number; i++)
    {
        Product *product = malloc(sizeof(Product));
        if (product == NULL) goto close_file;

        if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

        string[strcspn(string, "\r\n")] = '\0';
        if (sscanf(string, "%s %d", product->P_id, &product->price) != 2) goto close_file;

        if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

        string[strcspn(string, "\r\n")] = '\0';
        strcpy(product->name, string);
        product->head = product->tail = NULL;
        product->next = NULL;
        product->stock = product->value = 0;

        P_Insert(&s->P_head, &s->P_tail, product);
    }

    // promotion
    if (fgets(string, sizeof(string), fin) == NULL) goto close_file;
    string[strcspn(string, "\r\n")] = '\0';
    s->promo = malloc(sizeof(Promo));
    if (s->promo == NULL) goto close_file;

    if (sscanf(string, "PROMO %d", &s->promo->active) != 1) goto close_file;

    if (s->promo->active == 1)
    {
        if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

        if (sscanf(string, "%s %d %s %d", s->promo->A, &s->promo->N_A, s->promo->B, &s->promo->P) != 4) goto close_file;
    }

    // total
    if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

    string[strcspn(string, "\r\n")] = '\0';
    if (sscanf(string, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost) != 3) goto close_file;

    // batches
    if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

    string[strcspn(string, "\r\n")] = '\0';
    if (sscanf(string, "BATCHES %d", &s->batch_number) != 1) goto close_file;

    for (int i = 0; i < s->batch_number; i++)
    {
        Batch *batch = malloc(sizeof(Batch));
        if (batch == NULL) goto close_file;

        if (fgets(string, sizeof(string), fin) == NULL) goto close_file;

        char P_id[MAX_PCID];
        if (sscanf(string, "%s %d %d %d", P_id, &batch->B_id, &batch->quantity, &batch->unit_cost) != 4) goto close_file;
        batch->next = NULL;
        
        Product *product = s->P_head;
        while (product != NULL)
        {
            if (strcmp(product->P_id, P_id) == 0) break;
            product = product->next;
        }
        if (product == NULL) goto close_file;
        else
        {
            B_Insert(&product->head, &product->tail, batch);
            product->stock += batch->quantity;
            product->value += batch->quantity * batch->unit_cost;
        }
    }

    fclose(fin);
    return 0;

    close_file:
        fclose(fin);
        return 1;
}

int LOAD(Store *s, char *input)
{
    int state = Import_New_Data(s, input);
   
    return state;
}