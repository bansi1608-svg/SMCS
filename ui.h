#ifndef UI_H
#define UI_H

#include <gtk/gtk.h>

// ===== Window Showers =====
void show_login_window(GtkWidget *window);
void show_product_page(GtkWidget *window);
void show_customer_page(GtkWidget *window);
void show_cart_page(GtkWidget *window);   // <- add this too (for customer.c)

// ===== Manager Page =====
void rewrite_file_from_store(void);
void load_products_from_file(GtkListStore *store);
GtkWidget* create_product_list(void);
gboolean product_dialog(GtkWindow *parent, char *name, double *price, int *stock, char *desc, gboolean is_edit);
void on_add_product(GtkWidget *btn, gpointer win);
void on_edit_product(GtkWidget *btn, gpointer win);
void on_delete_product(GtkWidget *btn, gpointer win);
void on_checkout_clicked(GtkWidget *btn, gpointer win);

// ===== Customer Page =====
void add_to_cart_file(const char *name, double price);

// --- CART functions ---
void show_cart_page(GtkWidget *window);
void add_or_update_cart_item(const char *product, float price);

void load_customer_products(GtkListStore *store);
GtkWidget* create_customer_list(void);
GtkWidget* create_customer_page_content(GtkWidget *window);

#endif
