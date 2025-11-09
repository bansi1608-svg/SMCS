#include "ui.h"
#include <gtk/gtk.h>

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    show_login_window(NULL);  // ✅ pass NULL when starting app
    gtk_main();
    return 0;
}


// compile  : gcc `pkg-config --cflags gtk+-3.0` -o supermarket main.c login.c product.c cart.c customer.c `pkg-config --libs gtk+-3.0`
// run : ./supermarket