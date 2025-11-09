#include "ui.h"      // includes declarations for functions like show_login_window()
#include <string.h>  // for string operations (not used here directly)
#include <stdlib.h>  // for general memory and utility functions
#include <stdio.h>
#include <gtk/gtk.h>

// ----------------------------------------------------------
// Define file paths used in the customer module.
// These store persistent data for products and cart items.
// ----------------------------------------------------------
#define PRODUCT_FILE "products.txt"       // Contains available product list
#define CART_FILE "current_cart.txt"      // Contains the current customer's cart items
#define MAX_LINE 512                      // Maximum length for file line buffers

void on_add_to_cart(GtkWidget *btn, gpointer win);

// ----------------------------------------------------------
// GTK widgets and data models for the customer page
// ----------------------------------------------------------
// GtkListStore: used to store tabular data for the TreeView.
// In this context, `customer_store` holds product data for the customer screen.
static GtkListStore *customer_store = NULL;

// GtkWidget pointer for the TreeView that displays the product list.
static GtkWidget *customer_view = NULL;

/* ==========================================================
   Function: on_customer_logout_clicked()
   ----------------------------------------------------------
   PURPOSE:
   Handles the "Logout" button click from the Customer page.

   When the user clicks logout:
   ✅ The current Customer UI is destroyed (so it’s not visible anymore)
   ✅ The main window is reused to display the Login screen again.

   This avoids creating new windows every time someone logs in,
   making the app memory-efficient and simple to manage.
   ========================================================== */
void on_customer_logout_clicked(GtkWidget *btn, gpointer win) {

    /* ----------------------------------------------------------
       STEP 1: Identify the main window
       ----------------------------------------------------------
       GtkWidget *window = GTK_WIDGET(win);
       - The 'win' parameter is passed as user_data when connecting
         the signal in g_signal_connect().
       - Casting it to GtkWidget* allows us to manipulate it as a
         standard GTK window.
    */
    GtkWidget *window = GTK_WIDGET(win);

    /* ----------------------------------------------------------
       STEP 2: Destroy the current "Customer Page" layout
       ----------------------------------------------------------
       gtk_bin_get_child():
         - Retrieves the child widget that fills the GtkWindow.
         - In our app, each "page" (Login, Customer, Cart, etc.)
           replaces this one child dynamically.
       
       gtk_widget_destroy():
         - Destroys the widget (and all of its child widgets).
         - This removes the current UI screen completely.
         - Important: the GtkWindow itself remains open.
    */
    GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
    if (child)
        gtk_widget_destroy(child);

    /* ----------------------------------------------------------
       STEP 3: Reuse the same window for the Login screen
       ----------------------------------------------------------
       show_login_window():
         - A function (defined in login.c) that reconstructs
           the login interface inside the given GtkWindow.
         - Parameters:
             GTK_WIDGET(window): the existing window to reuse.
       
       This approach is more efficient than destroying and
       recreating the entire window.
    */
    show_login_window(window);
}



// ==========================================================
// Function: add_to_cart_file()
// ----------------------------------------------------------
// PURPOSE:
// Adds a product to the shopping cart file ("current_cart.txt").
// If the product already exists in the cart, it simply increments
// its quantity instead of adding a duplicate line.
//
// This function also refreshes the product list in the GTK interface
// so that "Out of Stock" labels update dynamically.
//
// Flow Summary:
//   1. Read the current cart from file
//   2. Check if the product already exists
//   3. If it exists → increase quantity
//      If not → add a new product line
//   4. Rewrite the updated cart file
//   5. Update the GTK product list (live refresh)
// ==========================================================
void add_to_cart_file(const char *name, double price) {

    /* ----------------------------------------------------------
       STEP 1: Open the existing cart file in read mode
       ----------------------------------------------------------
       fopen():
         - Opens a file and returns a FILE pointer.
         - "r" → read-only mode.
         - Returns NULL if file does not exist.

       Variables:
         lines[256][256] → stores each line from the file (up to 256 items).
         count → how many products currently in the file.
         found → flag to check if product already exists.
    */
    FILE *file = fopen(CART_FILE, "r");
    char lines[256][256];
    int count = 0;
    int found = 0;

    /* ----------------------------------------------------------
       STEP 2: Read all current lines from the cart file
       ----------------------------------------------------------
       fgets():
         - Reads one line from file into buffer.
         - Stops at newline or EOF.
       strcspn(str, "\n"):
         - Finds index of newline character and replaces it with '\0'
           so we remove trailing newlines.
    */
    if (file) {
        while (fgets(lines[count], sizeof(lines[count]), file)) {
            // Remove the newline character at the end of the line
            lines[count][strcspn(lines[count], "\n")] = 0;
            count++;
            if (count >= 256) break; // Prevent buffer overflow
        }
        fclose(file);
    }

    /* ----------------------------------------------------------
       STEP 3: Check if the product already exists in the cart
       ----------------------------------------------------------
       for-loop:
         - Iterates over each existing line in the cart file.

       sscanf():
         - Parses a formatted string (like reading a CSV).
         - "%127[^,]" → read string until comma.
         - "%lf" → read a double.
         - "%d" → read an integer.
         - Used here to extract:
             pname → Product name
             pprice → Product price
             qty → Quantity
             ptotal → Total price for that product
    */
    for (int i = 0; i < count; i++) {
        char pname[128];
        double pprice, ptotal;
        int qty;

        // Parse the CSV-like line: name,price,quantity,total
        if (sscanf(lines[i], "%127[^,],%lf,%d,%lf", pname, &pprice, &qty, &ptotal) == 4) {

            // strcmp():
            //   - Compares the current product name with the one being added.
            //   - Returns 0 if they match.
            if (strcmp(pname, name) == 0) {

                // If product exists, increase its quantity by 1
                qty++;

                // Recalculate total = unit_price * quantity
                ptotal = qty * pprice;

                // sprintf():
                //   - Formats the updated info back into the same line string.
                sprintf(lines[i], "%s,%.2f,%d,%.2f", pname, pprice, qty, ptotal);

                found = 1; // mark product as found
                break;
            }
        }
    }

    /* ----------------------------------------------------------
       STEP 4: If the product was not found, add a new entry
       ----------------------------------------------------------
       sprintf():
         - Writes formatted string "Name,Price,1,Total" into the array.
       count++:
         - Increments the total number of lines in memory.
    */
    if (!found && count < 256) {
        sprintf(lines[count], "%s,%.2f,%d,%.2f", name, price, 1, price);
        count++;
    }

    /* ----------------------------------------------------------
       STEP 5: Rewrite the entire cart file with updated data
       ----------------------------------------------------------
       fopen("w"):
         - Opens the file in write mode.
         - Overwrites existing content.
       fprintf():
         - Writes each updated line back into the file.
    */
    file = fopen(CART_FILE, "w");
    if (!file) {
        // g_printerr():
        //   - Prints an error message to the terminal using GLib’s safe printer.
        g_printerr("❌ Could not open %s for writing\n", CART_FILE);
        return;
    }

    // Write each line (updated or new) to the file
    for (int i = 0; i < count; i++) {
        fprintf(file, "%s\n", lines[i]);
    }
    fclose(file);

    /* ----------------------------------------------------------
       STEP 6: Update GTK interface live
       ----------------------------------------------------------
       gtk_list_store_clear():
         - Clears the GTK list store used to display available products.
         - This ensures that “Out of Stock” statuses update correctly.

       load_customer_products():
         - Reloads the products from the master product file and cart,
           ensuring that if stock changed, it's reflected in UI.

       add_or_update_cart_item():
         - Updates the in-memory cart GTK table (not just the file)
           so that the cart GUI shows the updated quantity instantly.
    */
    gtk_list_store_clear(customer_store);
    load_customer_products(customer_store);
    add_or_update_cart_item(name, price);
}


// ==========================================================
// Function: load_customer_products()
// ----------------------------------------------------------
// PURPOSE:
// Loads the list of available products from "products.txt"
// into the GTK ListStore (used by the TreeView in the
// Customer shopping page).
//
// It also reads "current_cart.txt" to find how many of each
// product the user has already added, and disables (marks)
// items that are out of stock or have reached their limit.
//
// Flow Summary:
//   1. Read the customer's current cart to know quantities.
//   2. Read the main product list from file.
//   3. For each product, check available stock vs items in cart.
//   4. Add each product row to GTK ListStore, marking
//      “(OUT OF STOCK)” if not available.
//
// PARAMETERS:
//   store → pointer to the GtkListStore that displays the product table.
// ==========================================================
void load_customer_products(GtkListStore *store) {

    /* ----------------------------------------------------------
       STEP 1: Read the customer's current cart data (cart file)
       ----------------------------------------------------------
       fopen():
         - Opens the cart file in "read" mode.
         - CART_FILE = "current_cart.txt"

       We'll store the names and quantities of all products
       that are currently in the cart so we can later compare
       them with available stock in the product list.
    */
    FILE *cart = fopen(CART_FILE, "r");

    // Arrays to store up to 256 items currently in cart.
    char cart_names[256][128];
    int cart_qty[256];
    int cart_count = 0;

    /* ----------------------------------------------------------
       STEP 2: If the cart file exists, read it line by line
       ----------------------------------------------------------
       fgets():
         - Reads one line from file.
       sscanf():
         - Parses formatted text (CSV-like).
         - "%127[^,]" → read a string until a comma.
         - "%lf" → double (price).
         - "%d" → integer (quantity).
         - "%lf" → another double (total).

       Example of one line:
           Milk (1L),45.50,2,91.00
       → name="Milk (1L)", price=45.50, qty=2, total=91.00
    */
    if (cart) {
        char line[MAX_LINE];
        while (fgets(line, sizeof(line), cart)) {
            char name[128];
            double price, total;
            int qty;

            // Parse the line into fields
            if (sscanf(line, "%127[^,],%lf,%d,%lf", name, &price, &qty, &total) == 4) {
                // Store the product name and quantity
                strcpy(cart_names[cart_count], name);
                cart_qty[cart_count] = qty;
                cart_count++;
            }
        }
        fclose(cart); // close file to free system resources
    }

    /* ----------------------------------------------------------
       STEP 3: Open the main product list ("products.txt")
       ----------------------------------------------------------
       fopen("r"):
         - Opens the product database file in read-only mode.

       Each line in this file looks like:
           Bread,45.00,25,Soft brown loaf
       → name, price, stock, description
    */
    FILE *file = fopen(PRODUCT_FILE, "r");

    // Handle missing file safely (avoid crash)
    if (!file) {
        g_printerr("⚠️ Could not open %s\n", PRODUCT_FILE);
        return;
    }

    // Buffers to store each line and a TreeView iterator
    char line[MAX_LINE];
    GtkTreeIter iter; // iterator points to rows in GtkListStore

    /* ----------------------------------------------------------
       STEP 4: Read products line by line and extract data
       ----------------------------------------------------------
       fgets():
         - Reads one line per product.
       strcspn(line, "\n"):
         - Finds the newline character and replaces it with '\0'
           to clean the line.

       sscanf():
         - Reads name, price, stock, and optional description.
         - We use %255[^\n] for description (read until newline).
    */
    while (fgets(line, sizeof(line), file)) {
        // Remove newline at the end
        line[strcspn(line, "\n")] = 0;

        // Variables for product fields
        char pname[128], desc[256];
        double price = 0;
        int stock = 0;

        // Parse product info from line
        if (sscanf(line, "%127[^,],%lf,%d,%255[^\n]", pname, &price, &stock, desc) < 3)
            continue; // Skip malformed or incomplete lines

        /* ----------------------------------------------------------
           STEP 5: Check if this product is already in the cart
           ----------------------------------------------------------
           We loop through all cart_names[] from Step 2.
           If the product name matches, we record how many
           items are already in the cart.
        */
        int in_cart = 0;
        for (int i = 0; i < cart_count; i++) {
            if (strcmp(cart_names[i], pname) == 0) {
                in_cart = cart_qty[i];
                break;
            }
        }

        /* ----------------------------------------------------------
           STEP 6: Determine if the product can still be bought
           ----------------------------------------------------------
           Logic:
             can_buy = TRUE  → product still has available stock.
             can_buy = FALSE → out of stock or all units in cart.

           Stock comparison:
             (stock > in_cart) → still available
             (stock <= in_cart) → fully reserved in cart
        */
        gboolean can_buy = (stock > in_cart && stock > 0);

        /* ----------------------------------------------------------
           STEP 7: Prepare the row text (with "OUT OF STOCK" tag)
           ----------------------------------------------------------
           g_strdup_printf():
             - Works like sprintf() but dynamically allocates memory.
             - Returns gchar* that must be freed with g_free().
        */
        gchar *row_text;
        if (!can_buy)
            row_text = g_strdup_printf("%s (OUT OF STOCK)", pname);
        else
            row_text = g_strdup(pname);

        /* ----------------------------------------------------------
           STEP 8: Insert row into GTK ListStore
           ----------------------------------------------------------
           gtk_list_store_append():
             - Adds a new empty row to the store.
             - &iter is used to reference that row.

           gtk_list_store_set():
             - Sets column values for the row.
             - Columns:
                 0 → Product Name
                 1 → Price
                 2 → Description
             - The -1 at the end means "end of argument list".
        */
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            0, row_text,  // Column 0 → product name
            1, price,     // Column 1 → product price
            2, desc,      // Column 2 → product description
            -1);

        // g_free():
        //   - Frees memory allocated by g_strdup_printf()
        g_free(row_text);
    }

    /* ----------------------------------------------------------
       STEP 9: Close the product file
       ----------------------------------------------------------
       fclose():
         - Always close files to release memory and file handles.
    */
    fclose(file);
}

/* ==========================================================
   Function: create_customer_list()
   ----------------------------------------------------------
   PURPOSE:
   This function creates the customer’s product table that
   lists all items available for purchase along with price
   and description.

   The table uses a GtkTreeView with 3 columns:
     1️⃣ Product Name
     2️⃣ Price (₹)
     3️⃣ Description

   Each column is equally spaced, resizable, and fills
   the entire width of the window.

   GTK COMPONENTS USED:
     • GtkTreeView — The table itself
     • GtkListStore — The data model (holds rows)
     • GtkCellRendererText — Renders text in each cell
     • GtkTreeViewColumn — Defines column properties
     • PangoFontDescription — Controls font size/style
   ========================================================== */
GtkWidget* create_customer_list(void) {

    /* ----------------------------------------------------------
       STEP 1: Create the TreeView (the main table widget)
       ----------------------------------------------------------
       gtk_tree_view_new():
         → Creates a new empty table that will display data
         → Returns a GtkWidget* (the view component)
    */
    GtkWidget *view = gtk_tree_view_new();

    /* ----------------------------------------------------------
       STEP 2: Set up the font style for table content
       ----------------------------------------------------------
       pango_font_description_from_string():
         → Creates a font description object from a string.
         → Example "Sans 16" = Sans-serif font, size 16.
    */
    PangoFontDescription *font_desc = pango_font_description_from_string("Sans 16");

    /* ----------------------------------------------------------
       STEP 3: Create a GtkListStore (data model for table)
       ----------------------------------------------------------
       gtk_list_store_new():
         → Defines the structure (columns) for the table.
         → Arguments:
             (num_columns, type1, type2, type3)
         → G_TYPE_STRING = string, G_TYPE_FLOAT = float value
    */
    customer_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_FLOAT, G_TYPE_STRING);

    // Load data from products.txt into the model
    load_customer_products(customer_store);

    /* ----------------------------------------------------------
       STEP 4: Connect the data model to the table
       ----------------------------------------------------------
       gtk_tree_view_set_model():
         → Links the GtkTreeView to its data model (GtkListStore)
    */
    gtk_tree_view_set_model(GTK_TREE_VIEW(view), GTK_TREE_MODEL(customer_store));
    customer_view = view;

    /* ==========================================================
       COLUMN 1: Product Name
       ========================================================== */

    // Create a text renderer for the column
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();

    /* g_object_set():
       → Used to modify properties of GTK objects.
       → Here we set:
           font-desc = our font style
           xalign = text alignment (0.0 = left)
           ypad = vertical padding
    */
    g_object_set(renderer, "font-desc", font_desc, "xalign", 0.0, "ypad", 10, NULL);

    /* gtk_tree_view_column_new_with_attributes():
       → Creates a new column for the table.
       → Parameters:
           "Product" = Column title
           renderer  = Object to display text
           "text", 0 = Use column index 0 of GtkListStore
    */
    GtkTreeViewColumn *col_product =
        gtk_tree_view_column_new_with_attributes("Product", renderer, "text", 0, NULL);

    // Set column behavior
    gtk_tree_view_column_set_expand(col_product, TRUE);      // Let column auto-expand
    gtk_tree_view_column_set_resizable(col_product, TRUE);   // Allow manual resize
    gtk_tree_view_column_set_alignment(col_product, 0.5);    // Center header text
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col_product); // Add to table

    /* ==========================================================
       COLUMN 2: Price (₹)
       ========================================================== */

    renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer, "font-desc", font_desc, "xalign", 0.5, "ypad", 10, NULL);

    GtkTreeViewColumn *col_price =
        gtk_tree_view_column_new_with_attributes("Price (₹)", renderer, "text", 1, NULL);

    gtk_tree_view_column_set_expand(col_price, TRUE);
    gtk_tree_view_column_set_resizable(col_price, TRUE);
    gtk_tree_view_column_set_alignment(col_price, 0.5);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col_price);

    /* ==========================================================
       COLUMN 3: Description
       ========================================================== */

    renderer = gtk_cell_renderer_text_new();

    /* g_object_set() for wrapping long descriptions:
         wrap-width = max width before wrapping text
         wrap-mode = break lines at word or character boundaries
    */
    g_object_set(renderer,
        "font-desc", font_desc,
        "xalign", 0.0,
        "ypad", 10,
        "wrap-width", 400,
        "wrap-mode", PANGO_WRAP_WORD_CHAR,
        NULL);

    GtkTreeViewColumn *col_desc =
        gtk_tree_view_column_new_with_attributes("Description", renderer, "text", 2, NULL);

    gtk_tree_view_column_set_expand(col_desc, TRUE);
    gtk_tree_view_column_set_resizable(col_desc, TRUE);
    gtk_tree_view_column_set_alignment(col_desc, 0.5);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col_desc);

    /* ----------------------------------------------------------
       STEP 5: Configure overall table behavior
       ----------------------------------------------------------
       gtk_tree_view_set_headers_visible():
         → TRUE = show column titles
       gtk_widget_set_hexpand() / gtk_widget_set_vexpand():
         → Make table fill available space in window
       gtk_tree_view_set_enable_search():
         → Allows searching rows by typing
       gtk_tree_view_set_grid_lines():
         → Adds visible grid borders between rows/columns
    */
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(view), TRUE);
    gtk_widget_set_hexpand(view, TRUE);
    gtk_widget_set_vexpand(view, TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(view), TRUE);
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(view), GTK_TREE_VIEW_GRID_LINES_BOTH);

    /* ----------------------------------------------------------
       STEP 6: Cleanup (free memory)
       ----------------------------------------------------------
       pango_font_description_free():
         → Frees font descriptor memory
       g_object_unref():
         → Releases reference to GtkListStore (model)
    */
    pango_font_description_free(font_desc);
    g_object_unref(customer_store);

    // Finally return the completed table widget
    return view;
}






// ==========================================================
// Function: create_customer_page_content()
// ----------------------------------------------------------
// PURPOSE:
// Builds the entire Customer Page UI layout.
//
// This includes:
//   ✅ A scrollable product list (TreeView)
//   ✅ "Add to Cart" button
//   ✅ "View Cart" button
//   ✅ "Log Out" button
//
// The layout uses a vertical box (VBox) to stack widgets
// vertically, and a horizontal box (HBox) to align buttons.
//
// PARAMETERS:
//   window → The main GtkWindow, passed for callback actions.
//
// RETURN VALUE:
//   GtkWidget* → The completed VBox layout to display.
// ==========================================================
GtkWidget* create_customer_page_content(GtkWidget *window) {

    /* ----------------------------------------------------------
       STEP 1: Create a vertical box container (main layout)
       ----------------------------------------------------------
       gtk_box_new():
         - Creates a new container that arranges widgets in a line.
         - Parameters:
             GTK_ORIENTATION_VERTICAL → stack items vertically
             20 → space between child widgets (pixels)

       gtk_container_set_border_width():
         - Adds padding around the edges of the box.
         - Makes layout less cramped and more readable.
    */
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 20);

    /* ----------------------------------------------------------
       STEP 2: Create a scrollable area for the product list
       ----------------------------------------------------------
       gtk_scrolled_window_new():
         - Creates a scrollable container (adds scrollbars automatically).
         - Parameters: (NULL, NULL) → use default horizontal/vertical adjustments.

       gtk_widget_set_vexpand() / gtk_widget_set_hexpand():
         - These allow the scroll area to expand and fill available space
           when the window is resized.
    */
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);

    /* ----------------------------------------------------------
       STEP 3: Create the actual product list (TreeView)
       ----------------------------------------------------------
       create_customer_list():
         - Custom function that builds a GtkTreeView showing
           Product, Price, and Description.
         - Returns a GtkWidget* representing that list.
       
       gtk_container_add():
         - Adds the product list (TreeView) inside the scroll container.
         - The scrolled window now becomes the viewport for the table.
    */
    GtkWidget *view = create_customer_list();
    gtk_container_add(GTK_CONTAINER(scroll), view);

    /* ----------------------------------------------------------
       STEP 4: Create a horizontal box for action buttons
       ----------------------------------------------------------
       gtk_box_new():
         - Creates another box layout but this time horizontal.
         - Used to align buttons side-by-side.
    */
    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);

    /* ----------------------------------------------------------
       STEP 5: Create the action buttons
       ----------------------------------------------------------
       gtk_button_new_with_label():
         - Creates a clickable button with text label.
         - Each button performs a different action when clicked.
    */
    GtkWidget *add_btn = gtk_button_new_with_label("➕ Add to Cart");
    GtkWidget *cart_btn = gtk_button_new_with_label("🛒 View Cart");
    GtkWidget *logout_btn = gtk_button_new_with_label("🚪 Log Out");

    /* ----------------------------------------------------------
       STEP 6: Set button sizes
       ----------------------------------------------------------
       gtk_widget_set_size_request():
         - Defines minimum width and height for the buttons.
         - Parameters:
             (widget, width, height)
         - Ensures all buttons have consistent size.
    */
    gtk_widget_set_size_request(add_btn, 180, 60);
    gtk_widget_set_size_request(cart_btn, 180, 60);
    gtk_widget_set_size_request(logout_btn, 180, 60);

    /* ----------------------------------------------------------
       STEP 7: Connect buttons to their respective callbacks
       ----------------------------------------------------------
       g_signal_connect():
         - Connects a GTK signal (like "clicked") to a callback function.
         - When the user clicks the button, the specified function runs.

       Parameters:
         (widget, "clicked", G_CALLBACK(function_name), user_data)

       g_signal_connect_swapped():
         - Similar, but swaps the order of parameters passed to the callback.
         - Useful when callback expects the window as first parameter.
    */
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_to_cart), window);
    g_signal_connect_swapped(cart_btn, "clicked", G_CALLBACK(show_cart_page), window);
    g_signal_connect(logout_btn, "clicked", G_CALLBACK(on_customer_logout_clicked), window);

    /* ----------------------------------------------------------
       STEP 8: Pack the buttons into the horizontal button box
       ----------------------------------------------------------
       gtk_box_pack_start():
         - Adds widgets to the start (left side) of the HBox.
       gtk_box_pack_end():
         - Adds widgets to the end (right side).

       Parameters:
         GTK_BOX(container) → The parent box
         widget → The child widget (button)
         expand → Whether to expand if more space is available
         fill → Whether to use all allocated space
         padding → Extra space (pixels) around the widget
    */
    gtk_box_pack_start(GTK_BOX(btn_box), add_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), cart_btn, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(btn_box), logout_btn, FALSE, FALSE, 0);

    /* ----------------------------------------------------------
       STEP 9: Arrange scroll area and buttons vertically
       ----------------------------------------------------------
       gtk_box_pack_start():
         - Adds the scrollable product list at the top (main area).
         - TRUE, TRUE → allow expansion and filling of extra space.

       gtk_box_pack_end():
         - Adds the button bar at the bottom.
         - FALSE, FALSE → buttons keep their natural size.
    */
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(vbox), btn_box, FALSE, FALSE, 0);

    /* ----------------------------------------------------------
       STEP 10: Return the finished VBox layout
       ----------------------------------------------------------
       The returned layout can be added directly to the main window.
    */
    return vbox;
}

// ==========================================================
// Function: show_customer_page()
// ----------------------------------------------------------
// PURPOSE:
// Displays the Customer Shopping Page in the main application
// window. It removes any previous page (e.g., login, cart),
// then creates and loads the customer interface.
//
// This is essentially a "page switcher" — it clears the window
// and replaces the content with the customer layout.
//
// PARAMETERS:
//   window → The main application window (GtkWidget*).
// ==========================================================
void show_customer_page(GtkWidget *window) {

    /* ----------------------------------------------------------
       STEP 1: Set the window title
       ----------------------------------------------------------
       gtk_window_set_title():
         - Updates the text shown in the title bar of the window.
         - Parameters:
             GTK_WINDOW(window) → type-cast from GtkWidget* to GtkWindow*
             "Customer Shop" → new title text to display.
       Why?
         - Visually indicates which page the user is on.
         - Titles help identify windows in taskbars and Alt+Tab lists.
    */
    gtk_window_set_title(GTK_WINDOW(window), "Customer Shop");

    /* ----------------------------------------------------------
       STEP 2: Remove the current page (if any)
       ----------------------------------------------------------
       gtk_bin_get_child():
         - Returns the *only* child widget inside a GtkWindow.
           (GTK windows can have exactly one direct child container.)
         - Example: the Login page, Cart page, or any layout box.
       
       gtk_widget_destroy():
         - Removes and frees the widget (and all its children)
           from the window.
         - Prevents multiple pages overlapping in one window.
       
       Why?
         - Each “page” in your app (Login, Customer, Cart, etc.)
           fully replaces the previous one. This keeps your UI clean.
    */
    GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
    if (child)
        gtk_widget_destroy(child);

    /* ----------------------------------------------------------
       STEP 3: Create the new page layout (Customer page)
       ----------------------------------------------------------
       create_customer_page_content():
         - Builds and returns a vertical layout (VBox) containing:
             • The product list (TreeView)
             • Action buttons (Add, Cart, Logout)
         - Takes the same window pointer as argument because
           the buttons use it for navigation callbacks.
    */
    GtkWidget *page = create_customer_page_content(window);

    /* ----------------------------------------------------------
       STEP 4: Attach the new page to the window
       ----------------------------------------------------------
       gtk_container_add():
         - Adds the newly created VBox (page layout)
           as the single child of the window.
         - Since we already destroyed the old page,
           this becomes the only visible content.
    */
    gtk_container_add(GTK_CONTAINER(window), page);

    /* ----------------------------------------------------------
       STEP 5: Make all widgets visible
       ----------------------------------------------------------
       gtk_widget_show_all():
         - Recursively shows the window and all widgets
           inside it (buttons, lists, boxes, etc.).
         - Without this, the new UI would not be displayed.
    */
    gtk_widget_show_all(window);

    /* ==========================================================
   Add to Cart Button Callback
   ----------------------------------------------------------
   Triggered when the "➕ Add to Cart" button is clicked.
   It retrieves the selected product from the list and adds
   it to the current cart file.
   ========================================================== */


}
void on_add_to_cart(GtkWidget *btn, gpointer win) {
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(customer_view));
    GtkTreeIter iter;
    
    // Check if any product is selected
    if (gtk_tree_selection_get_selected(sel, NULL, &iter)) {
        gchar *name, *desc;
        gfloat price;

        // Extract values from the selected row
        gtk_tree_model_get(GTK_TREE_MODEL(customer_store), &iter,
                           0, &name,
                           1, &price,
                           2, &desc,
                           -1);

        // Call the helper to add this product to the cart file
        add_to_cart_file(name, price);

        // Notify user
        GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win),
                                                GTK_DIALOG_MODAL,
                                                GTK_MESSAGE_INFO,
                                                GTK_BUTTONS_OK,
                                                "✅ Added '%s' to cart!", name);
        gtk_window_set_title(GTK_WINDOW(dlg), "Item Added");
        gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);

        g_free(name);
        g_free(desc);
    } else {
        // If no product selected
        GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win),
                                                GTK_DIALOG_MODAL,
                                                GTK_MESSAGE_INFO,
                                                GTK_BUTTONS_OK,
                                                "Please select a product first!");
        gtk_window_set_title(GTK_WINDOW(dlg), "No Selection");
        gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);
    }
}
