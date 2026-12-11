#include "store.h"

int CART(Store *s, char *C_id)
{
    Cart *new_cart = malloc(sizeof(Cart));
    if (new_cart == NULL) return 1;

    strcpy(new_cart->C_id, C_id);
    new_cart->head = new_cart->tail = NULL;
    new_cart->next = NULL;

    C_Insert(&s->C_head, &s->C_tail, new_cart);

    return 0;
}

int ADD(Store *s, char *C_id, char *P_id, int qty)
{
    Cart *ptr_cart = s->C_head;
    // 找推車
    while (ptr_cart != NULL)
    {
        if (strcmp(ptr_cart->C_id, C_id) == 0) break;
        ptr_cart = ptr_cart->next;
    }
    // 找不到
    if (ptr_cart == NULL) return 1;
    // 找到了，換product
    else 
    {
        Product *ptr_product = s->P_head;
        while (ptr_product != NULL)
        {
            if (strcmp(ptr_product->P_id, P_id) == 0) break;
            ptr_product = ptr_product->next;
        }
        // 沒找到
        if (ptr_product == NULL) return 2;
        // 找到了，如果這個item出現過了就合併，沒有這個也照ID排
        else
        {
            Item *item = ptr_cart->head;
            while (item != NULL)
            {
                if (strcmp(item->product->P_id, P_id) == 0)
                {
                    item->qty += qty;
                    break;
                }
                item = item->next;
            }
            if (item == NULL)
            {
                item = malloc(sizeof(Item));
                item->product = ptr_product;
                item->next = NULL;
                item->qty = qty;
                item->cost = item->total = 0;
                I_Insert(&ptr_cart->head, &ptr_cart->tail, item);
            }

            printf("OK ADD %s %s %d\n", C_id, P_id, item->qty);
        }    
    }

    return 0;
}

static int If_Checkout_Valid(Cart *cart)
{
    Item *item = cart->head;
    while (item != NULL)
    {
        if (item->product->price == -1) return 2; // 沒有價格
        if (item->product->stock < item->qty)
        {
            printf("ERR INSUFFICIENT %s\n", item->product->P_id) ;
            return 3; // stock不夠
        }
        
        // 走到這裡就是這個item可以啦
        item = item->next;
    }

    return 0;
}

static bool If_Promo_Ok(Store *s, Cart *cart)
{
    if (s->promo == NULL || s->promo->active == 0) return false;
    else
    {
        Item *item = cart->head;
        int count_A = 0;
        while (item != NULL)
        {
            if (strcmp(item->product->P_id, s->promo->A) == 0)
            {
                count_A += item->qty;
                break;
            }
            item = item->next;
        }
        if (count_A < s->promo->N_A) return false;
        return true;
    }
}

static int Delete_stock(Store *s, Product *product, int number)
{
    int cost = 0;
    Batch **ptr_batch = &product->head;
    while (number > 0)
    {
        if (number >= (*ptr_batch)->quantity)
        {
            number -= (*ptr_batch)->quantity;
            product->stock -= (*ptr_batch)->quantity;

            int batch_cost = (*ptr_batch)->quantity * (*ptr_batch)->unit_cost;
            product->value -= batch_cost;
            cost += batch_cost;
            s->batch_number--;
            
            Batch *temp = (*ptr_batch)->next;
            free(*ptr_batch);
            *ptr_batch = temp;

            if (*ptr_batch == NULL) product->tail = NULL;
        }
        else
        {
            (*ptr_batch)->quantity -= number;
            product->stock -= number;
            

            int batch_cost = (*ptr_batch)->unit_cost * number;
            product->value -= batch_cost;
            cost += batch_cost;
            
            number = 0;
        }
    }

    return cost;
}

static void Checkout_This_Item(Store *s, Item *item, bool is_promo)
{
    // 算錢
    int subtotal = 0;
    int price = item->product->price;
    int qty = item->qty;
    int P = (is_promo && strcmp(item->product->P_id, s->promo->B) == 0) ? s->promo->P : 100;

    subtotal = (price * qty * P + 50) / 100;
    if (is_promo && strcmp(item->product->P_id, s->promo->B) == 0) printf("  %s x%d @%d *%d%% = %d\n", item->product->P_id, item->qty, item->product->price, P, subtotal);
    else printf("  %s x%d @%d = %d\n", item->product->P_id, item->qty, item->product->price, subtotal);

    // 扣stock
    int cost = Delete_stock(s, item->product, qty);

    // 存檔
    item->cost = cost;
    item->total = subtotal;
}

static Product *Find_Best_Gift(Store *s)
{
    Product *ptr = s->P_head;
    Product *best_product = NULL;
    int first = 1;
    int x;
    while (ptr != NULL)
    {
        if (ptr->stock > 0 && ptr->price != -1)
        {
            int y = ptr->price - ptr->head->unit_cost;
            if (first)
            {
                x = y;
                best_product = ptr;
                first = 0;
            }
            if (y < x)
            {
                x = y;
                best_product = ptr;
            }
        }
        
        ptr = ptr->next;
    }
    return best_product;
}

static void Delete_The_Cart(Store *s, Cart *cart)
{
    Item *ptr = cart->head;
    while (ptr != NULL)
    {
        Item *temp = ptr->next;
        free(ptr);
        ptr = temp;
    }
    
    Cart *curr = s->C_head;
    Cart *prev = NULL;
    while (curr != NULL)
    {
        if (strcmp(curr->C_id, cart->C_id) == 0) break;
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) return;
    else if (prev == NULL)
    {
        s->C_head = curr->next;
        if (curr->next == NULL) s->C_tail = NULL;
    }
    else if (curr == s->C_tail) s->C_tail = prev;
    else prev->next = curr->next;

    free(curr);
}

int CHECKOUT(Store *s, char *C_id)
{
    // 先找Cart
    Cart *cart = s->C_head;
    while (cart != NULL)
    {
        if (strcmp(cart->C_id, C_id) == 0) break;
        cart = cart->next;
    }
    // 找不到cart
    if (cart == NULL) return 1;
    else
    {
        // 1. 先找product，對完price後對stock，2. 然後算subtotal跟扣stock最後算cost，3. 找禮物
        int state = If_Checkout_Valid(cart);
        if (state)  
        {
            Delete_The_Cart(s, cart);
            return state;
        }

        // 2. 走到這已經可以結帳了
        printf("RECEIPT %s\n", cart->C_id);
        Item *item = cart->head;
        bool is_promo = If_Promo_Ok(s, cart);
        while (item != NULL)
        {
            Checkout_This_Item(s, item, is_promo);
            item = item->next;
        }
        int total = 0, cost = 0;
        item = cart->head;
        while (item != NULL)
        {
            total += item->total;
            cost += item->cost;
            item = item->next;
        }
        printf("TOTAL %d\nCOST %d\n", total, cost);

        // 3. 送禮物
        int gift_number = total / 1000;
        int gift_cost = 0;

        if (gift_number == 0)
        {
            printf("GIFT none\n");
        }
        else
        {
            while (gift_number > 0)
            {
                Product *ptr_gift = Find_Best_Gift(s); // 有可能會是NULL喔
                if (ptr_gift == NULL)
                {
                    printf("GIFT_SHORT %d\n", gift_number);
                    break;
                }

                printf("GIFT %s @%d\n", ptr_gift->P_id, ptr_gift->head->unit_cost);
                gift_cost += Delete_stock(s, ptr_gift, 1);
                gift_number--;
            }
            
        }

        printf("PROFIT %d\n", total - cost - gift_cost);

        // 存檔
        s->gift_cost += gift_cost;
        s->revenue += total;
        s->cogs += cost;
    }
    Delete_The_Cart(s, cart);
    return 0;
}
