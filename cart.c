#include "ui.h"        
/*
✅ Includes the header file "ui.h" — this contains declarations for other functions used in the project, 
   like show_customer_page(), show_product_page(), etc.
   Including this file ensures the compiler knows these functions exist elsewhere.
*/

#include <string.h>    
/*
✅ Provides standard C string-handling functions such as:
   - strcpy, strcmp, strlen, strstr, strtok, strcspn
   These help manipulate character arrays safely.
*/

#include <stdlib.h>    
/*
✅ Gives access to general utility functions like:
   - malloc(), free()   → memory management
   - atoi(), atof()     → string-to-number conversion
   - exit(), rand()     → program control and randomness
*/

#include <time.h>      
/*
✅ Provides functions and data structures for working with dates and times:
   - time() → gets the current system time
   - localtime() → converts it to a human-readable format
   Used later to print time/date in the bill.
*/

#include <gtk/gtk.h>


// -----------------------
// Forward declarations
// -----------------------
void on_back_to_products(GtkWidget *btn, gpointer win);
void on_edit_cart(GtkWidget *btn, gpointer win);
void on_delete_cart(GtkWidget *btn, gpointer win);
/*
✅ These are "forward declarations" for functions that appear later in the file.
   This tells the compiler what their signatures look like — so we can call them before they’re defined.
   Each takes:
   - GtkWidget *btn → pointer to the button widget that was clicked
   - gpointer win → a generic pointer (void*) that points to the main window or another structure
*/


// -----------------------
// Constants / Macros
// -----------------------
#define CART_FILE "current_cart.txt"   // Name of the temporary cart data file
#define BILL_FILE "bills.txt"          // File to store finalized checkout bills
#define MAX_LINE 512                   // Max characters per line (safety limit for file reading)

/*
✅ #define creates constant macros — symbolic names that get replaced before compilation.
   Example:
   `fopen(CART_FILE, "r")` → becomes `fopen("current_cart.txt", "r")`
*/


// -----------------------
// File-wide global variables
// -----------------------
static GtkListStore *cart_store = NULL;  
/*
✅ GtkListStore:
   - A GTK data structure used to store table-like data in memory (like a spreadsheet).
   - Each "row" can hold multiple "columns" (e.g., product name, price, quantity).
   - 'static' means this variable can only be accessed inside this file (private to cart.c).
*/

static GtkWidget *cart_view = NULL;    
/*
✅ GtkWidget:
   - The base class for ALL visual UI elements in GTK (windows, buttons, labels, etc.).
   - cart_view will later be used as a GtkTreeView — a visual table to show cart items.
*/


/* ==========================================================
   Helper Function: trim_str()
   ----------------------------------------------------------
   Removes leading and trailing spaces/newlines from a string.
   Useful because when we read lines from files using fgets(),
   they often contain '\n' at the end.
   ========================================================== */
char *trim_str(const char *src) {
    // g_strdup() is a GLib function that duplicates a string (like strdup()).
    // It allocates new memory and copies src → returns pointer to the new copy.
    char *s = g_strdup(src);
    /*
    ✅ Parameters:
        src → const char*, the source string to copy
    ✅ Returns:
        new char* → copy of the string stored in new memory (must be freed with g_free())
    ✅ Why needed:
        We don’t want to modify the original string, so we work on a copy.
    */

    // g_strstrip() removes whitespace (spaces, tabs, newlines) from both ends of a string.
    // It modifies the string directly (in-place).
    g_strstrip(s);
    /*
    ✅ Parameters:
        s → (char*) pointer to a modifiable string
    ✅ Returns:
        Same pointer, now cleaned.
    ✅ Example:
        Before: "  apple\n"
        After : "apple"
    ✅ Why needed:
        File data may contain spaces/newlines — cleaning ensures string comparisons (strcmp) work correctly.
    */

    // Return cleaned version of the string.
    // The caller is responsible for freeing this memory later using g_free().
    return s;
}


/* ==========================================================
   Helper Function: strrstr()
   ----------------------------------------------------------
   Finds the *last* occurrence of a substring (needle)
   inside another string (haystack).
   The C library provides strstr() for first occurrence,
   but not a reverse search — so we implement it manually.
   ========================================================== */
const char *strrstr(const char *haystack, const char *needle) {
    const char *last = NULL;   // Keeps track of the last position we found the substring.
    const char *p = haystack;  // Start scanning from the beginning of haystack.

    size_t len = strlen(needle); // Calculate the substring's length once for efficiency.
    /*
    ✅ strlen():
        Input  → const char* string
        Output → size_t (integer) number of characters before '\0'
    ✅ Example:
        strlen("bill") = 4
    */

    // If substring is empty (needle = ""), we return the start of haystack.
    if (len == 0) return haystack;

    /*
    ✅ strstr():
        Standard C function: finds *first* occurrence of one string inside another.
        Syntax: strstr(const char *haystack, const char *needle)
        Returns pointer to first match, or NULL if not found.
    */

    while ((p = strstr(p, needle)) != NULL) {
        // Whenever strstr() finds a match:
        last = p;     // Store the address of this match (it might be the last one)
        p += len;     // Move pointer forward so strstr() can look for next occurrence
    }

    // Return the last match found (or NULL if none)
    return last;
}

/*
============================================================
🧠  EXPLANATION OF DESIGN CHOICES
------------------------------------------------------------
➡ trim_str():
   - Real-world data often comes from text files.
   - fgets() appends '\n' at end of each line; if not removed,
     strcmp("Apple", "Apple\n") will fail.
   - g_strstrip() avoids such issues cleanly.

➡ strrstr():
   - Useful for reading "bills.txt" — we might have many bills stored over time,
     and we want to show the most recent one.
   - So we find the last "================ BILL ================" line.
   - The C standard library doesn’t have a function for "last occurrence",
     so we implement it manually using strstr() in a loop.

➡ GLib vs Standard C:
   - g_strdup() and g_strstrip() are GLib utilities that are safer and more feature-rich than raw C counterparts.
   - They integrate well with GTK memory management (e.g., g_free instead of free).
============================================================
*/

/* ==========================================================
   Function: update_product_stock_after_checkout()
   ----------------------------------------------------------
   PURPOSE:
   After checkout, reduce the stock quantity of each product 
   in "products.txt" based on what the user bought in the cart.

   Example:
     If "Apple" had 10 in stock and user bought 2 → it becomes 8.
   ========================================================== */
void update_product_stock_after_checkout() {
    // Open current cart file in read mode — this file contains what the customer just bought.
    FILE *cart = fopen(CART_FILE, "r");

    // fopen() returns NULL if file couldn’t be opened (e.g. file missing or permissions issue)
    // In that case, we return early because we can’t proceed without cart data.
    if (!cart) return;

    // --- Step 1: Load purchased items from cart into arrays ---
    char cart_line[MAX_LINE];              // buffer to store one line at a time
    char purchased_names[256][128];        // array to hold up to 256 product names
    int purchased_qty[256];                // parallel array for quantities
    int count = 0;                         // number of items read

    // fgets() reads one line from file safely, up to MAX_LINE characters.
    // It includes '\n' at end of line, which we remove manually.
    while (fgets(cart_line, sizeof(cart_line), cart)) {
        cart_line[strcspn(cart_line, "\n")] = 0;  
        /*
        ✅ strcspn(cart_line, "\n") returns index of first newline '\n'
        ✅ We replace it with '\0' (null terminator) to remove the newline.
        */

        // Variables for parsed values
        char name[128]; 
        double price, total; 
        int qty;

        // sscanf() extracts data from a comma-separated line.
        // Format: "%127[^,]" → read string until comma (max 127 chars)
        // "%lf" → read double (for price)
        // "%d"  → read integer (for quantity)
        // "%lf" → read double (for total)
        // Returns the number of successful conversions.
        if (sscanf(cart_line, "%127[^,],%lf,%d,%lf", name, &price, &qty, &total) == 4) {
            // If parsing was successful, copy data into arrays
            strcpy(purchased_names[count], name);
            purchased_qty[count] = qty;
            count++;
        }
    }

    // Always close file after use to free system resources
    fclose(cart);


    // --- Step 2: Read and update 'products.txt' in memory ---
    FILE *prod = fopen("products.txt", "r");
    if (!prod) return;   // If products file not found, just stop (nothing to update)

    char prod_line[MAX_LINE];         // Buffer for product lines
    char all_lines[512][MAX_LINE];    // Temporary array to hold updated product lines
    int prod_count = 0;               // Number of products processed

    // Read all products from file one by one
    while (fgets(prod_line, sizeof(prod_line), prod)) {
        prod_line[strcspn(prod_line, "\n")] = 0; // Remove newline as before

        // Variables for parsing
        char pname[128], desc[256];
        double price;
        int stock;

        // Parse line: ProductName,Price,Stock,Description
        // sscanf() tries to extract up to 4 values; sometimes desc may be missing, so we accept >=3
        if (sscanf(prod_line, "%127[^,],%lf,%d,%255[^\n]", pname, &price, &stock, desc) >= 3) {
            
            // 🔍 Check if this product was purchased by customer
            for (int i = 0; i < count; i++) {
                if (strcmp(purchased_names[i], pname) == 0) {
                    // Reduce stock by purchased quantity
                    stock -= purchased_qty[i];
                    if (stock < 0) stock = 0;  // Prevent negative stock
                    break;  // No need to check further for this product
                }
            }

            // sprintf() formats the updated data into a string to be saved later
            sprintf(all_lines[prod_count], "%s,%.2f,%d,%s", pname, price, stock, desc);
            prod_count++;
        }
    }
    fclose(prod);  // close original products.txt after reading all lines

    // --- Step 3: Rewrite products.txt with updated stock ---
    FILE *out = fopen("products.txt", "w");
    if (!out) return;  // If we can’t open for writing, just stop.

    // Loop through all updated product lines and write them back to file.
    for (int i = 0; i < prod_count; i++) {
        fprintf(out, "%s\n", all_lines[i]);
    }

    fclose(out);  // close updated file to save changes
}

/* ==========================================================
   Function: rewrite_cart_file()
   ----------------------------------------------------------
   PURPOSE:
   Rewrites the "current_cart.txt" file so that it exactly 
   matches the current GTK cart list (cart_store).

   Why important:
   The GUI and text file must always stay in sync.
   If user edits cart in GUI, we need to save it.
   ========================================================== */
void rewrite_cart_file() {
    // Open cart file in write mode ("w")
    // This erases any old content and starts writing from scratch
    FILE *file = fopen(CART_FILE, "w");
    if (!file) return;   // Fail-safe — if unable to open, just exit

    GtkTreeIter iter;  // Used to iterate over each row in the cart
    // Get the first row of the cart store (if exists)
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(cart_store), &iter);

    // Loop through each row in GTK ListStore
    while (valid) {
        // Variables to store data fetched from current row
        gchar *name;   // product name (string)
        gfloat price;  // unit price
        gfloat total;  // total price (price × qty)
        gint qty;      // quantity

        // gtk_tree_model_get():
        // Extracts multiple column values from the current row.
        // Syntax:
        //   gtk_tree_model_get(model, &iter,
        //                      col_index_1, &variable_1,
        //                      col_index_2, &variable_2,
        //                      ..., -1);
        gtk_tree_model_get(GTK_TREE_MODEL(cart_store), &iter,
                           0, &name,    // Column 0 → Product name
                           1, &price,   // Column 1 → Unit price
                           2, &qty,     // Column 2 → Quantity
                           3, &total,   // Column 3 → Total price
                           -1);         // End of argument list marker

        // Write one line to file: "Product,Price,Qty,Total"
        fprintf(file, "%s,%.2f,%d,%.2f\n", name, price, qty, total);

        // Free memory allocated by GTK for 'name' string
        g_free(name);

        // Move iterator to next row in list store
        // Returns TRUE if another row exists, FALSE when done
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(cart_store), &iter);
    }

    // Close file after writing all rows
    fclose(file);
}



/* ==========================================================
   Add or Update Product in Cart 
   ========================================================== */

   /*
   PURPOSE:
   Adds a product to the shopping cart (GTK list + text file).

   If the product already exists → increase its quantity by 1.  
   If not → insert it as a new row.

   Why it’s important:
   This function keeps the in-memory cart (GtkListStore)
   synchronized with the file on disk (current_cart.txt)
    */
void add_or_update_cart_item(const char *product, float price) {
    // ✅ Safety check — if cart_store (our GTK data model) hasn’t been created yet,
    // it means the cart view doesn’t exist → we can’t update it.
    if (!cart_store) return;

    // GtkTreeIter is a special GTK structure that points to a *row* inside GtkListStore (our cart data).
    GtkTreeIter iter;

    // gtk_tree_model_get_iter_first() → moves 'iter' to the *first* row in the cart list.
    // Returns TRUE if there is at least one row, FALSE if the list is empty.
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(cart_store), &iter);

    // trim_str() removes leading/trailing spaces (we clean the input for reliable comparison)
    char *target = trim_str(product);

    // ✅ LOOP through all rows in the cart (to check if product already exists)
    while (valid) {
        gchar *existing_raw;  // Temporary pointer to hold product name from current row

        // gtk_tree_model_get() → fetches data from a GtkListStore row.
        // Parameters:
        //  - Model (GTK_TREE_MODEL(cart_store))
        //  - Iterator (which row to read)
        //  - Column index (0 → Product name)
        //  - &existing_raw → address where data will be stored
        //  - -1 → marks the end of the variable argument list.
        gtk_tree_model_get(GTK_TREE_MODEL(cart_store), &iter, 0, &existing_raw, -1);

        // Clean the fetched name to remove spaces/newlines
        char *existing = trim_str(existing_raw);

        // Compare the current row’s product name with the new one (case-insensitive)
        if (g_ascii_strcasecmp(existing, target) == 0) {
            // ✅ Product already exists → we need to increment its quantity.

            gint qty;        // variable for quantity
            gfloat old_price; // variable for unit price

            // Fetch column 1 (price) and 2 (quantity) from the same row
            gtk_tree_model_get(GTK_TREE_MODEL(cart_store), &iter, 1, &old_price, 2, &qty, -1);

            // Increase quantity by 1
            qty++;

            // Calculate new total = price × quantity
            float new_total = qty * old_price;

            // gtk_list_store_set() → updates existing row values.
            // Parameters:
            //   cart_store  → our data model
            //   &iter       → which row to update
            //   2           → column index (quantity)
            //   qty         → new quantity value
            //   3           → column index (total)
            //   new_total   → new total price
            //   -1          → end of argument list
            gtk_list_store_set(cart_store, &iter, 2, qty, 3, new_total, -1);

            // Free the dynamically allocated strings to avoid memory leaks
            g_free(existing_raw);
            g_free(existing);
            g_free(target);

            // Rewrite the text file (current_cart.txt) to reflect updated cart contents
            rewrite_cart_file();

            // Exit the function early because we handled the update
            return;
        }

        // Product did not match → free memory and move to next row
        g_free(existing_raw);
        g_free(existing);

        // gtk_tree_model_iter_next() → moves iterator to next row.
        // Returns TRUE if another row exists, FALSE if end of list.
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(cart_store), &iter);
    }

    // ----------------------------------------------------------
    // 🆕 If we reached here, it means product wasn’t found.
    // So we need to *add a new row* for this item.
    // ----------------------------------------------------------

    GtkTreeIter new_iter; // Iterator for the new row

    // gtk_list_store_append() → creates a new empty row at the end of the store.
    // It automatically updates 'new_iter' to point to that new row.
    gtk_list_store_append(cart_store, &new_iter);

    // gtk_list_store_set() → fills the columns for this new row.
    // Parameters:
    //   0 → product name
    //   1 → unit price
    //   2 → quantity (starts with 1)
    //   3 → total (price × quantity)
    gtk_list_store_set(cart_store, &new_iter,
                       0, target,
                       1, price,
                       2, 1,
                       3, price,
                       -1);

    // Free string allocated by trim_str()
    g_free(target);

    // Finally, rewrite the file to save new cart content
    rewrite_cart_file();
}

/* ==========================================================
   Function: load_cart_from_file()
   ----------------------------------------------------------
   PURPOSE:
   Reads all items from the "current_cart.txt" file 
   and loads them into the GtkListStore (the in-memory model 
   used by the cart’s TreeView in the GUI).

   This function is usually called when:
     → The cart screen is first opened.
     → We need to refresh the displayed cart after startup.
   ========================================================== */
void load_cart_from_file(GtkListStore *store) {
    // fopen() opens a file for reading.
    // Parameters:
    //   "CART_FILE" → "current_cart.txt" (file path)
    //   "r"         → mode ("read-only")
    // Returns:
    //   FILE* pointer if successful, NULL if file doesn’t exist.
    FILE *file = fopen(CART_FILE, "r");

    // Safety check — if the file doesn’t exist (e.g., first app launch), return immediately.
    if (!file) return;

    char line[MAX_LINE];   // Temporary buffer for one line from the file
    GtkTreeIter iter;      // Iterator to reference a row in the ListStore

    // fgets() reads one line at a time safely (prevents buffer overflow)
    // Syntax:
    //   fgets(buffer, buffer_size, file_pointer)
    // It stops reading at '\n' or EOF, whichever comes first.
    while (fgets(line, sizeof(line), file)) {

        // strcspn(line, "\n") finds the position of newline '\n' in the line.
        // We then replace it with '\0' (null terminator) to remove newline from the end.
        line[strcspn(line, "\n")] = 0;

        // strtok() splits a string by a delimiter (in this case, comma).
        // First call → strtok(line, ",") returns first token before comma.
        // Returns NULL if there are no more tokens.
        char *token = strtok(line, ",");
        if (!token) continue;   // Skip empty/malformed lines.

        // Prepare variables to hold product details
        char product[128];
        double price = 0, total = 0;
        int qty = 0;

        // strncpy() safely copies strings up to a limit.
        // Ensures we don’t overflow product[] if token is longer than 127 chars.
        strncpy(product, token, sizeof(product));

        // Always null-terminate manually (in case input was too long)
        product[sizeof(product) - 1] = '\0';

        // strtok(NULL, ",") continues splitting the same string.
        // Each call returns the next token after the previous comma.
        token = strtok(NULL, ",");
        if (!token) continue;
        // atof() converts string to floating-point number.
        // Example: "50.25" → 50.25
        price = atof(token);

        // Next token → quantity (integer)
        token = strtok(NULL, ",");
        if (!token) continue;
        // atoi() converts string to integer.
        // Example: "3" → 3
        qty = atoi(token);

        // Next token → total price (float)
        token = strtok(NULL, ",");
        if (!token) continue;
        total = atof(token);

        // ------------------------------------------------------------
        // Now that we have all data (product, price, qty, total),
        // we insert it into the GtkListStore (our cart model).
        // ------------------------------------------------------------

        // gtk_list_store_append() → adds a new empty row at the end of ListStore.
        // Parameters:
        //   store → the GtkListStore to modify.
        //   &iter → iterator variable to point to the new row (so we can fill it).
        gtk_list_store_append(store, &iter);

        // gtk_list_store_set() → fills values in a ListStore row.
        // Syntax:
        //   gtk_list_store_set(store, &iter,
        //                      column_index, value,
        //                      column_index, value,
        //                      ..., -1);
        //
        // Columns here:
        //   0 → Product name (string)
        //   1 → Price (float)
        //   2 → Quantity (int)
        //   3 → Total (float)
        gtk_list_store_set(store, &iter,
                           0, product,
                           1, price,
                           2, qty,
                           3, total,
                           -1);
    }

    // ✅ Once all lines are read, close the file to free resources.
    fclose(file);
}


/* ==========================================================
   Function: create_cart_list()
   ----------------------------------------------------------
   PURPOSE:
   Creates and returns the GtkTreeView (table) for displaying
   cart items in the GUI.

   - It loads data from current_cart.txt (via load_cart_from_file)
   - It defines 4 columns: Product | Price | Qty | Total
   - Each column expands equally to fill the entire window width
   - Fonts and alignment are customized using Pango & GTK APIs
   ========================================================== */
GtkWidget* create_cart_list(void) {
    /*
     ----------------------------------------------------------
     STEP 1: Create a GTK List Store (Data Model)
     ----------------------------------------------------------
     gtk_list_store_new() → Creates a new empty data model.

     Parameters:
       4 → number of columns
       G_TYPE_STRING → Column 0 (Product name)
       G_TYPE_FLOAT  → Column 1 (Price)
       G_TYPE_INT    → Column 2 (Quantity)
       G_TYPE_FLOAT  → Column 3 (Total)

     Each row in this model corresponds to one product in the cart.
    */
    cart_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_FLOAT, G_TYPE_INT, G_TYPE_FLOAT);

    // Load data from the file into our list store.
    load_cart_from_file(cart_store);

    /*
     ----------------------------------------------------------
     STEP 2: Create a TreeView (Visual Representation)
     ----------------------------------------------------------
     gtk_tree_view_new_with_model() creates the table (TreeView)
     and links it directly to our data model (cart_store).
     */
    GtkWidget *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(cart_store));

    // Save reference for other functions (like edit/delete to access later)
    cart_view = view;

    /*
     ----------------------------------------------------------
     STEP 3: Set Font Style
     ----------------------------------------------------------
     PangoFontDescription is used to describe font details:
       - "Sans 15" means a Sans-serif font with size 15 pt
       - pango_font_description_from_string() parses this string
     */
    PangoFontDescription *font = pango_font_description_from_string("Sans 15");

    GtkCellRenderer *r;        // Responsible for how text appears inside each cell
    GtkTreeViewColumn *col;    // Defines one column (title + data binding)

    /*
     ----------------------------------------------------------
     STEP 4: Add Each Column (with Equal Expansion)
     ----------------------------------------------------------
     We'll make all columns expand evenly using:
         gtk_tree_view_column_set_expand(column, TRUE);
     This lets them share space equally to fill the full width.
    */

    // 🧩 COLUMN 0: Product
    r = gtk_cell_renderer_text_new();  // Creates a text renderer (for plain text cells)
    g_object_set(r,
                 "font-desc", font,   // apply our font
                 "xalign", 0.0,       // left align text
                 "ypad", 6,           // small vertical padding for better spacing
                 NULL);
    col = gtk_tree_view_column_new_with_attributes("Product", r, "text", 0, NULL);
    gtk_tree_view_column_set_expand(col, TRUE);  // expand equally
    gtk_tree_view_column_set_resizable(col, TRUE); // allow user to resize manually
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col); // add column to view

    // 🧩 COLUMN 1: Price (₹)
    r = gtk_cell_renderer_text_new();
    g_object_set(r, "font-desc", font, "xalign", 1.0, NULL);  // right align numeric data
    col = gtk_tree_view_column_new_with_attributes("Price (₹)", r, "text", 1, NULL);
    gtk_tree_view_column_set_expand(col, TRUE);
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col);

    // 🧩 COLUMN 2: Qty
    r = gtk_cell_renderer_text_new();
    g_object_set(r, "font-desc", font, "xalign", 0.5, NULL);  // center align quantities
    col = gtk_tree_view_column_new_with_attributes("Qty", r, "text", 2, NULL);
    gtk_tree_view_column_set_expand(col, TRUE);
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col);

    // 🧩 COLUMN 3: Total (₹)
    r = gtk_cell_renderer_text_new();
    g_object_set(r, "font-desc", font, "xalign", 1.0, NULL);  // right align currency
    col = gtk_tree_view_column_new_with_attributes("Total (₹)", r, "text", 3, NULL);
    gtk_tree_view_column_set_expand(col, TRUE);
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), col);

    /*
     ----------------------------------------------------------
     STEP 5: TreeView Settings
     ----------------------------------------------------------
     Make sure headers are visible and all columns share space.
     */
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(view), TRUE); // show column titles
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(view), GTK_TREE_VIEW_GRID_LINES_BOTH);
    gtk_widget_set_hexpand(view, TRUE);  // allow horizontal expansion
    gtk_widget_set_vexpand(view, TRUE);  // allow vertical expansion

    /*
     ----------------------------------------------------------
     STEP 6: Clean up
     ----------------------------------------------------------
     Once the font is applied, we can free the description.
     */
    pango_font_description_free(font);

    // Return the fully configured cart view widget
    return view;
}

/* ==========================================================
   Function: show_bill_screen()
   ----------------------------------------------------------
   PURPOSE:
   Display the most recent bill as a centered "receipt" card
   that looks realistic (white paper on light background).
   The receipt is a fixed-width framed box centered in the window,
   with a scrollable text area for the bill contents and a
   final amount + Back button below it.

   Notes:
   - This is GTK+3 code (uses gtk_style_context_add_provider_for_screen,
     GtkFrame, GtkTextView, GtkTextBuffer, GtkTextTag).
   - Comments explain each GTK / GLib / stdio call and its parameters.
   ========================================================== */
void show_bill_screen(GtkWidget *window, double total, double discount) {
    /* --------------------------
       1) Set window title and remove previous content
       -------------------------- */
    gtk_window_set_title(GTK_WINDOW(window), "🧾 Final Bill");

    // gtk_bin_get_child() returns the one child inside the window (if any).
    // We destroy it so the window contains only our receipt UI.
    GtkWidget *old_child = gtk_bin_get_child(GTK_BIN(window));
    if (old_child)
        gtk_widget_destroy(old_child);

    /* --------------------------
       2) Optional global CSS for receipt card
       -------------------------- */
    // Create simple CSS to style the receipt frame to look like paper:
    // - white background, a subtle border, and padding.
    // We use a widget name "receipt-frame" and style that.
    const char *css = 
        "#receipt-frame {"
        "  background: #ffffff;"
        "  border: 1px solid #dcdcdc;"
        "  border-radius: 4px;"
        "  padding: 18px;"
        "}"
        "#receipt-title {"
        "  color: #00796B;"
        "  font-weight: bold;"
        "  font-size: 28px;"
        "}";
    // Create a GtkCssProvider, load CSS string into it.
    GtkCssProvider *provider = gtk_css_provider_new();
    // gtk_css_provider_load_from_data: loads CSS from a string.
    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    // Apply this provider to the default screen so our named widgets pick up styles.
    // gtk_style_context_add_provider_for_screen applies provider for the entire screen at PRIORITY_USER.
    GdkScreen *screen = gdk_screen_get_default();
    gtk_style_context_add_provider_for_screen(screen,
                                              GTK_STYLE_PROVIDER(provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_USER);
    // provider ref can be unreffed when no longer needed; Gtk keeps it alive for screen usage.
    g_object_unref(provider);

    /* --------------------------
       3) Create outer layout: a centered container that fills the window
       -------------------------- */
    // A top-level vertical box to hold everything (receipt card + final amount + button)
    GtkWidget *root_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    // Add padding around the full layout
    gtk_container_set_border_width(GTK_CONTAINER(root_vbox), 24);

    // Make root_vbox expand to occupy available window space
    gtk_widget_set_hexpand(root_vbox, TRUE);
    gtk_widget_set_vexpand(root_vbox, TRUE);

    // Center content inside the root VBox
    gtk_widget_set_halign(root_vbox, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(root_vbox, GTK_ALIGN_CENTER);

    /* --------------------------
       4) Create the "receipt card" frame (fixed width)
       -------------------------- */
    // GtkFrame gives a visible framed container.
    GtkWidget *frame = gtk_frame_new(NULL);
    // Give the frame a name so CSS can target it (#receipt-frame).
    gtk_widget_set_name(frame, "receipt-frame");

    // We'll set a fixed width so the receipt looks like paper on desktop.
    // Use a reasonable width (e.g., 620 px). Height left flexible.
    gtk_widget_set_size_request(frame, 620, -1);

    // To center the frame in the root_vbox, set its alignment
    gtk_widget_set_halign(frame, GTK_ALIGN_CENTER);

    // Create an inner box to pack title + scrolled text inside the frame
    GtkWidget *frame_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(frame_vbox), 8);

    /* --------------------------
       5) Receipt heading (centered)
       -------------------------- */
    // Create a label for the heading. We'll style it using name + markup.
    GtkWidget *heading = gtk_label_new(NULL);
    gtk_widget_set_name(heading, "receipt-title"); // matched by CSS
    // Use markup to add a small emoji + text with default fallback font styling.
    gtk_label_set_markup(GTK_LABEL(heading),
                         "<span weight='bold'>🧾  Supermarket Receipt</span>");
    // Center heading horizontally inside frame
    gtk_widget_set_halign(heading, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(frame_vbox), heading, FALSE, FALSE, 0);

    /* --------------------------
       6) Scrollable TextView for bill contents
       -------------------------- */
    // Create scrolled window to hold the text view
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    // Allow the scrolled window to expand and fill the frame area
    gtk_widget_set_hexpand(scrolled, TRUE);
    gtk_widget_set_vexpand(scrolled, TRUE);
    // Optional: set minimal height so short bills still look OK (e.g., 360 px)
    gtk_widget_set_size_request(scrolled, -1, 360);

    // Create the TextView (multi-line text display)
    GtkWidget *textview = gtk_text_view_new();
    // Make the TextView read-only (receipt should not be editable)
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview), FALSE);
    // Hide the insertion cursor for a printed look
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(textview), FALSE);
    // Use word/char wrapping to keep text within the card width
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(textview), GTK_WRAP_WORD_CHAR);

    // Use a monospace font so columns align nicely like a printed receipt
    PangoFontDescription *mono = pango_font_description_from_string("Monospace 13");
    GtkStyleContext *context = gtk_widget_get_style_context(textview);
    
    gtk_css_provider_load_from_data(provider, "textview { font-family: Monospace; font-size: 15pt; }", -1, NULL);
    gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
    g_object_unref(provider);

    // Place the textview inside the scrolled window
    gtk_container_add(GTK_CONTAINER(scrolled), textview);
    // Add the scrolled window into the frame's vbox
    gtk_box_pack_start(GTK_BOX(frame_vbox), scrolled, TRUE, TRUE, 0);

    /* --------------------------
       7) Load the latest bill from file into the TextView buffer
       -------------------------- */
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    // Prepare a tag for center-justified header text and for monospace left text
    GtkTextTagTable *tag_table = gtk_text_buffer_get_tag_table(buffer);

    // Create a "center" tag for center-justifying the receipt header lines (if needed)
    GtkTextTag *center_tag = gtk_text_buffer_create_tag(buffer, "center",
                                                        "justification", GTK_JUSTIFY_CENTER,
                                                        NULL);
    // Create a "mono-left" tag to enforce left justification for the main bill body
    GtkTextTag *mono_tag = gtk_text_buffer_create_tag(buffer, "mono-left",
                                                      "justification", GTK_JUSTIFY_LEFT,
                                                      "family", "Monospace",
                                                      "size", (gint)(13 * PANGO_SCALE),
                                                      NULL);

    // Read bills file whole content to locate the last bill block
    FILE *f = fopen(BILL_FILE, "r");
    if (f) {
        // Seek to end to get size, allocate buffer, read whole file
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        rewind(f);
        // Safety: if file is empty, handle size==0
        char *all = malloc((size > 0 ? size : 0) + 1);
        if (size > 0) fread(all, 1, size, f);
        all[size] = '\0';
        fclose(f);

        // Find last bill marker; fallback to full file if not found
        char *last = (char *)strrstr(all, "================ BILL ================");
        if (!last) last = all;

        // Clear buffer and insert the bill text
        gtk_text_buffer_set_text(buffer, "", -1);
        GtkTextIter start, end;
        gtk_text_buffer_get_start_iter(buffer, &start);
        gtk_text_buffer_get_end_iter(buffer, &end);

        // Insert a small header (centered) above the bill body
        gtk_text_buffer_insert(buffer, &end, "\n", -1);


        // Insert bill body using mono-left tag (left-justified monospace)
        gtk_text_buffer_insert_with_tags_by_name(buffer, &end, last, -1, "mono-left", NULL);

        free(all);
    } else {
        // If file missing, set a friendly message
        gtk_text_buffer_set_text(buffer, "\n⚠️ No bill available!\n\n", -1);
    }

    /* --------------------------
       8) Pack the frame contents and attach frame to root
       -------------------------- */
    // Put inner frame_vbox inside the frame
    gtk_container_add(GTK_CONTAINER(frame), frame_vbox);
    // Pack the frame into the root vbox (centered)
    gtk_box_pack_start(GTK_BOX(root_vbox), frame, FALSE, FALSE, 0);

    /* --------------------------
       9) Final amount label under the receipt (centered, bold green)
       -------------------------- */
    char amt_msg[128];
    sprintf(amt_msg, "Final Amount: ₹%.2f%s", total, discount > 0 ? " (10% discount applied)" : "");

    GtkWidget *amt_lbl = gtk_label_new(NULL);
    // Using markup to style text; g_strdup_printf returns allocated string so gtk_label_set_markup copies it - free afterward
    gchar *markup = g_strdup_printf("<span font='18' weight='bold' foreground='#1B5E20'>%s</span>", amt_msg);
    gtk_label_set_markup(GTK_LABEL(amt_lbl), markup);
    g_free(markup);
    gtk_widget_set_halign(amt_lbl, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(root_vbox), amt_lbl, FALSE, FALSE, 12);

    /* --------------------------
       10) Back button centered beneath final amount
       -------------------------- */
    GtkWidget *back_btn = gtk_button_new_with_label("🔙 Back to Products");
    gtk_widget_set_size_request(back_btn, 220, 52);               // comfortable clickable size
    gtk_widget_set_halign(back_btn, GTK_ALIGN_CENTER);            // center horizontally
    // Add style class to button so it looks prominent
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "suggested-action");
    // Connect clicked signal to navigation callback
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_back_to_products), window);
    gtk_box_pack_start(GTK_BOX(root_vbox), back_btn, FALSE, FALSE, 8);

    /* --------------------------
       11) Attach the root layout to the window and show everything
       -------------------------- */
    gtk_container_add(GTK_CONTAINER(window), root_vbox);
    // Show all widgets recursively
    gtk_widget_show_all(window);

    /* --------------------------
       Note: We intentionally do not free the CSS provider or
       other widgets here; GTK owns them once added to containers.
       If you add providers repeatedly, you may want to manage them.
       -------------------------- */
}



/* ==========================================================
   Function: on_checkout_cart()
   ----------------------------------------------------------
   PURPOSE:
   This function is triggered when the user clicks 
   the **“Finish Checkout”** button.

   It performs these tasks in order:
     1️⃣ Generates a new bill file with all cart items.
     2️⃣ Calculates subtotal, discount, and grand total.
     3️⃣ Adds date/time for realism.
     4️⃣ Updates stock quantities in products.txt.
     5️⃣ Clears the cart and displays the bill on screen.
   ========================================================== */
void on_checkout_cart(GtkWidget *btn, gpointer win) {

    /* ----------------------------------------------------------
       STEP 1: Open (or create) the bill file for writing
       ----------------------------------------------------------
       fopen():
         - Opens or creates a file.
         - Parameters:
             BILL_FILE → "bills.txt"
             "w" → write mode (overwrites if exists)
         - Returns a FILE* pointer (or NULL if failed).
    */
    FILE *file = fopen(BILL_FILE, "w");
    if (!file) return; // Safety check — exit if file cannot open

    /* ----------------------------------------------------------
       STEP 2: Initialize variables
       ----------------------------------------------------------
       GtkTreeIter → an iterator used to loop over each row
       of the GTK ListStore (cart_store).
    */
    GtkTreeIter iter;

    // gtk_tree_model_get_iter_first():
    //   - Moves iterator to the first row in the list store.
    //   - Returns TRUE if there’s at least one row, FALSE if empty.
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(cart_store), &iter);

    double subtotal = 0.0;  // will hold running total of all items

    /* ----------------------------------------------------------
       STEP 3: Write header lines for the bill
       ----------------------------------------------------------
       fprintf():
         - Works like printf() but writes to a file instead.
         - Formats text and numbers neatly for display.
    */
    fprintf(file, "================ BILL ================\n");
    fprintf(file, "%-20s %-8s %-5s %-10s\n", "Product", "Price", "Qty", "Total");
    fprintf(file, "-------------------------------------\n");

    /* ----------------------------------------------------------
       STEP 4: Loop through all cart items
       ----------------------------------------------------------
       gtk_tree_model_get():
         - Retrieves data from a specific row (iter).
         - Parameters:
             model → GTK_TREE_MODEL(cart_store)
             iter → current row
             column index → variable to store value
             -1 → marks the end of arguments
       gtk_tree_model_iter_next():
         - Moves iterator to next row.
         - Returns TRUE if another row exists.
    */
    while (valid) {
        gchar *name;        // product name (string)
        gfloat price, total; // price and line total
        gint qty;            // quantity purchased

        gtk_tree_model_get(GTK_TREE_MODEL(cart_store), &iter,
                           0, &name,   // Product name (column 0)
                           1, &price,  // Price (column 1)
                           2, &qty,    // Quantity (column 2)
                           3, &total,  // Total (column 3)
                           -1);

        // Write formatted item info to file
        fprintf(file, "%-20s ₹%-7.2f %-5d ₹%-8.2f\n", name, price, qty, total);

        // Add each product’s total to the running subtotal
        subtotal += total;

        // Free memory allocated for "name" by GTK
        g_free(name);

        // Move to next row
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(cart_store), &iter);
    }

    /* ----------------------------------------------------------
       STEP 5: Calculate totals and discounts
       ----------------------------------------------------------
       Subtotal: sum of all item totals
       Discount: applied only if subtotal > ₹1000
       Grand Total: subtotal - discount
    */
    fprintf(file, "-------------------------------------\n");
    fprintf(file, "Subtotal: ₹%.2f\n", subtotal);

    double discount = subtotal > 1000 ? subtotal * 0.10 : 0;
    if (discount > 0)
        fprintf(file, "Discount (10%%): -₹%.2f\n", discount);

    double grand = subtotal - discount;
    fprintf(file, "Grand Total: ₹%.2f\n", grand);

    /* ----------------------------------------------------------
       STEP 6: Add date and time
       ----------------------------------------------------------
       time_t now = time(NULL);
         - Fetches current system time.
       localtime():
         - Converts it into a readable date structure (tm).
       fprintf():
         - Writes formatted date/time to file.
    */
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    fprintf(file, "Date: %02d-%02d-%04d %02d:%02d:%02d\n",
            t->tm_mday,        // day of month
            t->tm_mon + 1,     // months since January (0–11)
            t->tm_year + 1900, // years since 1900
            t->tm_hour, t->tm_min, t->tm_sec);
    fprintf(file, "=====================================\n");

    // Close the file after writing
    fclose(file);

    /* ----------------------------------------------------------
       STEP 7: Update product stock after checkout
       ----------------------------------------------------------
       Calls a custom helper function that reduces the stock
       of each purchased item in products.txt.
    */
    update_product_stock_after_checkout();

    /* ----------------------------------------------------------
       STEP 8: Clear cart and refresh interface
       ----------------------------------------------------------
       remove():
         - Deletes the CART_FILE (current_cart.txt) so the next
           shopping session starts empty.
       gtk_list_store_clear():
         - Removes all rows from the cart view model.
    */
    remove(CART_FILE);
    gtk_list_store_clear(cart_store);

    /* ----------------------------------------------------------
       STEP 9: Show the final bill screen
       ----------------------------------------------------------
       show_bill_screen():
         - Displays the final receipt in a new GUI page.
         - Parameters:
             GTK_WIDGET(win) → main window
             grand → total price after discount
             discount → applied discount
    */
    show_bill_screen(GTK_WIDGET(win), grand, discount);
}


/* ==========================================================
   Function: on_back_to_products()
   ----------------------------------------------------------
   PURPOSE:
   Simple navigation callback to go back from the cart/bill page
   to the product selection (customer) page.
   ========================================================== */
void on_back_to_products(GtkWidget *btn, gpointer win) {
    // show_customer_page():
    //   - Replaces the window content with the customer product list.
    //   - Allows the user to continue shopping.
    show_customer_page(GTK_WIDGET(win));
}


/* ==========================================================
   Function: show_cart_page()
   ----------------------------------------------------------
   PURPOSE:
   Displays the customer's shopping cart window.

   ✅ Contains a scrollable table showing cart items.
   ✅ All table columns are evenly spaced across the window.
   ✅ Includes action buttons: Back, Edit, Delete, Checkout.
   ✅ Explains every GTK function used in detail.
   ========================================================== */
void show_cart_page(GtkWidget *window) {

    /* ----------------------------------------------------------
       STEP 1: Set the window title and remove any previous screen
       ----------------------------------------------------------
       gtk_window_set_title():
         - Sets the text in the title bar.
         - Parameters:
             GTK_WINDOW(window): cast generic widget to window type
             "Customer Cart": title to show.
    */
    gtk_window_set_title(GTK_WINDOW(window), "🛒 Customer Cart");

    // gtk_bin_get_child():
    //   - Retrieves the widget currently inside the window (if any).
    //   - We destroy it before loading a new layout.
    GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
    if (child)
        gtk_widget_destroy(child);

    /* ----------------------------------------------------------
       STEP 2: Create a vertical container (VBox)
       ----------------------------------------------------------
       gtk_box_new():
         - Creates a new box to organize widgets vertically.
         - Parameters:
             GTK_ORIENTATION_VERTICAL → stack widgets top to bottom
             15 → spacing (pixels) between elements
       gtk_container_set_border_width():
         - Adds padding around the edges of the box (like CSS margin).
    */
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 20);

    /* ----------------------------------------------------------
       STEP 3: Create scrollable cart table
       ----------------------------------------------------------
       gtk_scrolled_window_new():
         - Creates a container that adds scrollbars automatically
           when content exceeds available space.
       gtk_widget_set_hexpand()/vexpand():
         - Allow widget to expand horizontally and vertically
           to fill available window space.
    */
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);

    /* ----------------------------------------------------------
       STEP 4: Create the cart table view (TreeView)
       ----------------------------------------------------------
       create_cart_list():
         - Custom helper that creates a GtkTreeView with 4 columns:
           Product | Price | Qty | Total
         - Inside it, each column expands equally to fill the width.
    */
    GtkWidget *view = create_cart_list();

    // gtk_container_add():
    //   - Adds the TreeView inside the scrollable window.
    gtk_container_add(GTK_CONTAINER(scroll), view);

    /* ----------------------------------------------------------
       STEP 5: Create horizontal button box
       ----------------------------------------------------------
       gtk_box_new():
         - Create another box, this time horizontally oriented.
         - Buttons will be placed side-by-side.
    */
    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);

    /* ----------------------------------------------------------
       STEP 6: Create buttons for cart actions
       ----------------------------------------------------------
       gtk_button_new_with_label():
         - Creates a button widget displaying a label.
         - Example: "🔙 Back to Products" → user sees text + emoji.
       gtk_widget_set_size_request():
         - Sets the minimum size (width, height) for the button.
    */
    GtkWidget *back = gtk_button_new_with_label("🔙 Back to Products");
    GtkWidget *edit = gtk_button_new_with_label("✏️ Edit Item");
    GtkWidget *del  = gtk_button_new_with_label("🗑️ Delete Item");
    GtkWidget *chk  = gtk_button_new_with_label("✅ Finish Checkout");

    gtk_widget_set_size_request(back, 200, 55);
    gtk_widget_set_size_request(edit, 150, 55);
    gtk_widget_set_size_request(del, 150, 55);
    gtk_widget_set_size_request(chk, 200, 55);

    // Center all buttons within the horizontal box
    gtk_widget_set_halign(btn_box, GTK_ALIGN_CENTER);

    /* ----------------------------------------------------------
       STEP 7: Connect each button to its callback function
       ----------------------------------------------------------
       g_signal_connect():
         - Connects a signal (like "clicked") from a widget to
           a callback function.
         - Parameters:
             widget → button to listen to
             "clicked" → signal name
             G_CALLBACK(func) → function to run when clicked
             window → pointer passed as argument to callback
    */
    g_signal_connect(back, "clicked", G_CALLBACK(on_back_to_products), window);
    g_signal_connect(edit, "clicked", G_CALLBACK(on_edit_cart), window);
    g_signal_connect(del,  "clicked", G_CALLBACK(on_delete_cart), window);
    g_signal_connect(chk,  "clicked", G_CALLBACK(on_checkout_cart), window);

    /* ----------------------------------------------------------
       STEP 8: Add buttons to the horizontal button box
       ----------------------------------------------------------
       gtk_box_pack_start()/pack_end():
         - Adds widgets to a box in order.
         - Parameters:
             GTK_BOX(btn_box) → parent container
             widget → button to add
             expand/fill flags → how much extra space to use
    */
    gtk_box_pack_start(GTK_BOX(btn_box), back, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), edit, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), del,  FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(btn_box), chk,   FALSE, FALSE, 0);

    /* ----------------------------------------------------------
       STEP 9: Assemble the full layout
       ----------------------------------------------------------
       The layout hierarchy:
           vbox
           ├── scroll (cart table)
           └── btn_box (buttons)
    */
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 10);
    gtk_box_pack_end(GTK_BOX(vbox), btn_box, FALSE, FALSE, 10);

    /* ----------------------------------------------------------
       STEP 10: Add layout to window and display
       ----------------------------------------------------------
       gtk_container_add():
         - Attaches our completed layout (vbox) to the window.
       gtk_widget_show_all():
         - Makes all widgets visible on screen.
    */
    gtk_container_add(GTK_CONTAINER(window), vbox);
    gtk_widget_show_all(window);
}

/* ==========================================================
   Function: on_edit_cart()
   ----------------------------------------------------------
   PURPOSE:
   Handles the logic when a user wants to edit the quantity
   of an item in their shopping cart.

   This function:
   ✅ Opens a dialog window to edit quantity
   ✅ Checks available stock from products.txt
   ✅ Updates the cart if the new quantity is valid
   ✅ Saves changes back to current_cart.txt
   ========================================================== */
void on_edit_cart(GtkWidget *btn, gpointer win) {
    /* ----------------------------------------------------------
       STEP 1: Get selected item from the cart table
       ----------------------------------------------------------
       gtk_tree_view_get_selection():
         - Returns the current selection object of the tree view.
       gtk_tree_selection_get_selected():
         - Retrieves the selected row and fills the iterator (iter).
         - Returns TRUE if a row is selected, else FALSE.
    */
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(cart_view));
    GtkTreeIter iter;

    if (gtk_tree_selection_get_selected(sel, NULL, &iter)) {
        // Declare variables to store cart item data
        gchar *name;
        gfloat price;
        gint qty;

        /* ----------------------------------------------------------
           STEP 2: Extract item details from selected row
           ----------------------------------------------------------
           gtk_tree_model_get():
             - Reads values from the row pointed by 'iter'.
             - Column indices correspond to your list store:
                 0 → Product Name
                 1 → Price
                 2 → Quantity
        */
        gtk_tree_model_get(GTK_TREE_MODEL(cart_store), &iter, 0, &name, 1, &price, 2, &qty, -1);

        /* ----------------------------------------------------------
           STEP 3: Create dialog window for editing quantity
           ----------------------------------------------------------
           gtk_dialog_new_with_buttons():
             - Creates a popup dialog box with custom buttons.
             - Parameters:
                 Title: "Edit Cart Item"
                 GTK_WINDOW(win): parent window
                 GTK_DIALOG_MODAL: block parent until closed
                 "_Save": OK button text
                 "_Cancel": Cancel button text
        */
        GtkWidget *dialog = gtk_dialog_new_with_buttons("Edit Cart Item",
                        GTK_WINDOW(win), GTK_DIALOG_MODAL,
                        "_Save", GTK_RESPONSE_OK,
                        "_Cancel", GTK_RESPONSE_CANCEL, NULL);

        gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 250);

        /* ----------------------------------------------------------
           STEP 4: Add a grid layout inside dialog
           ----------------------------------------------------------
           gtk_grid_new():
             - Creates a 2D layout container for form-like content.
           gtk_grid_set_row_spacing() / set_column_spacing():
             - Sets spacing between rows and columns.
           gtk_container_set_border_width():
             - Adds padding around grid edges.
        */
        GtkWidget *grid = gtk_grid_new();
        gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
        gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
        gtk_container_set_border_width(GTK_CONTAINER(grid), 15);

        // Create label and entry field for quantity input
        GtkWidget *lbl_qty = gtk_label_new("Quantity:");
        GtkWidget *entry_qty = gtk_entry_new();

        // Convert integer qty → string and set as default text
        char buf[16];
        sprintf(buf, "%d", qty);
        gtk_entry_set_text(GTK_ENTRY(entry_qty), buf);

        /* ----------------------------------------------------------
           STEP 5: Attach widgets to grid (like a form)
           ----------------------------------------------------------
           gtk_grid_attach():
             - Places widgets into specific grid cells.
             - Parameters: (grid, widget, column, row, width, height)
        */
        gtk_grid_attach(GTK_GRID(grid), lbl_qty, 0, 0, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), entry_qty, 1, 0, 1, 1);

        /* ----------------------------------------------------------
           STEP 6: Add grid to dialog content area
           ----------------------------------------------------------
           gtk_dialog_get_content_area():
             - Returns the box where dialog’s content goes.
           gtk_box_pack_start():
             - Adds the grid inside dialog’s main area.
        */
        gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), grid, TRUE, TRUE, 0);
        gtk_widget_show_all(dialog);

        /* ----------------------------------------------------------
           STEP 7: Wait for user input (blocks until button clicked)
           ----------------------------------------------------------
           gtk_dialog_run():
             - Runs dialog in a loop until user presses a button.
             - Returns response ID (e.g., GTK_RESPONSE_OK or CANCEL).
        */
        if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
            // Read updated quantity from entry field
            int new_qty = atoi(gtk_entry_get_text(GTK_ENTRY(entry_qty)));

            /* ----------------------------------------------------------
               STEP 8: Verify available stock for this product
               ----------------------------------------------------------
               fopen("products.txt", "r"):
                 - Opens the product list file in read mode.
               fgets():
                 - Reads each line into 'line' buffer.
               sscanf():
                 - Parses CSV-like lines into variables.
            */
            FILE *pf = fopen("products.txt", "r");
            int stock = -1;

            if (pf) {
                char line[MAX_LINE];
                char pname[128], desc[256];
                double price_temp;
                int s;

                // Loop through all product lines
                while (fgets(line, sizeof(line), pf)) {
                    // Extract data: product name, price, stock, description
                    if (sscanf(line, "%127[^,],%lf,%d,%255[^\n]", pname, &price_temp, &s, desc) >= 3) {
                        if (strcmp(pname, name) == 0) { // match product
                            stock = s;
                            break;
                        }
                    }
                }
                fclose(pf);
            }

            /* ----------------------------------------------------------
               STEP 9: Validate new quantity input
               ----------------------------------------------------------
               If user enters invalid quantity or exceeds stock limit,
               show an appropriate message dialog.
            */
            if (stock >= 0 && new_qty > stock) {
                // Not enough stock available
                GtkWidget *err = gtk_message_dialog_new(GTK_WINDOW(win),
                    GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                    "❌ Only %d units of '%s' available in stock!", stock, name);
                gtk_window_set_title(GTK_WINDOW(err), "Stock Limit");
                gtk_dialog_run(GTK_DIALOG(err));
                gtk_widget_destroy(err);
            } else if (new_qty <= 0) {
                // Quantity too small
                GtkWidget *err = gtk_message_dialog_new(GTK_WINDOW(win),
                    GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                    "❌ Quantity must be at least 1.");
                gtk_window_set_title(GTK_WINDOW(err), "Invalid Quantity");
                gtk_dialog_run(GTK_DIALOG(err));
                gtk_widget_destroy(err);
            } else {
                /* ----------------------------------------------------------
                   STEP 10: Apply valid quantity and update cart
                   ----------------------------------------------------------
                   gtk_list_store_set():
                     - Updates data in the model for this row.
                     - Parameters:
                         model → cart_store
                         iter → which row to update
                         column index, value, ...
                   rewrite_cart_file():
                     - Saves updated cart to current_cart.txt.
                */
                float new_total = new_qty * price;
                gtk_list_store_set(cart_store, &iter, 2, new_qty, 3, new_total, -1);
                rewrite_cart_file();
            }
        }

        // Close and clean up dialog
        gtk_widget_destroy(dialog);
        g_free(name); // free allocated string from gtk_tree_model_get()
    }
}


/* ==========================================================
   Function: on_delete_cart()
   ----------------------------------------------------------
   PURPOSE:
   Deletes the selected cart item when the "Delete" button
   is clicked.
   ========================================================== */
void on_delete_cart(GtkWidget *btn, gpointer win) {

    /* ----------------------------------------------------------
       STEP 1: Access selected item
       ----------------------------------------------------------
       gtk_tree_view_get_selection():
         - Returns selection manager for tree view.
       gtk_tree_selection_get_selected():
         - Returns TRUE if a row is selected.
    */
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(cart_view));
    GtkTreeIter iter;

    if (gtk_tree_selection_get_selected(sel, NULL, &iter)) {
        /* ----------------------------------------------------------
           STEP 2: Remove selected item from list store
           ----------------------------------------------------------
           gtk_list_store_remove():
             - Deletes a row from the model.
             - Automatically updates the GUI.
        */
        gtk_list_store_remove(cart_store, &iter);

        // Save updated cart to file
        rewrite_cart_file();

    } else {
        /* ----------------------------------------------------------
           STEP 3: No item selected → show info dialog
           ----------------------------------------------------------
           gtk_message_dialog_new():
             - Creates a popup info dialog.
             - Parameters:
                 GTK_WINDOW(win) → parent window
                 GTK_MESSAGE_INFO → type of message
                 GTK_BUTTONS_OK → single OK button
                 "Please select..." → message text
           gtk_dialog_run():
             - Waits until user closes dialog.
           gtk_widget_destroy():
             - Removes dialog after use.
        */
        GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL,
                                                GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
                                                "Please select an item to delete.");
        gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);
    }
}
