// manager page 
#include "ui.h" 
#include <string.h> 
#include <stdlib.h> 
#define MAX_LINE 512 
#define PRODUCT_FILE "products.txt" 

// Global pointers 
static GtkListStore *global_store = NULL; 
static GtkWidget *global_view = NULL;


// ==========================================================
// Function: rewrite_file_from_store()
// ----------------------------------------------------------
// PURPOSE:
// This function saves (rewrites) all products currently shown
// in the GTK ListStore (table) back into the products.txt file.
//
// It ensures the file always matches the current state of the GUI.
//
// Each line written to products.txt has the format:
//     ProductName,Price,Stock,Description
// ==========================================================
void rewrite_file_from_store() {
    /* ----------------------------------------------------------
       STEP 1: Open products.txt in write mode
       ----------------------------------------------------------
       FILE *file:
         - Pointer to a file object used for reading/writing.
       
       fopen(filename, "w"):
         - Opens file for writing.
         - If the file already exists → erases old content.
         - If it doesn’t exist → creates a new file.

       Always check if fopen() returns NULL (file cannot be opened).
    */
    FILE *file = fopen(PRODUCT_FILE, "w");
    if (!file) {
        // g_printerr → similar to printf, but prints to stderr (error console)
        g_printerr("❌ Cannot write to %s\n", PRODUCT_FILE);
        return;
    }

    /* ----------------------------------------------------------
       STEP 2: Prepare to iterate through all rows in GtkListStore
       ----------------------------------------------------------
       GtkListStore:
         - A GTK data structure used to store rows of data (like a table).
         - Each row has multiple columns (product name, price, stock, desc).

       GtkTreeIter:
         - Acts like a "cursor" to move from one row to the next.

       gtk_tree_model_get_iter_first():
         - Gets an iterator pointing to the first row.
         - Returns TRUE if at least one row exists.
         - Returns FALSE if the list is empty.
    */
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(global_store), &iter);

    /* ----------------------------------------------------------
       STEP 3: Loop through all rows
       ----------------------------------------------------------
       The loop continues as long as `valid` is TRUE.
       Inside the loop, we extract data for each row (product)
       and write it to the products.txt file.
    */
    while (valid) {
        gchar *name, *desc;  // gchar = GTK’s version of char (string)
        gfloat price;        // gfloat = GTK’s version of float
        gint stock;          // gint = GTK’s version of int

        /* ------------------------------------------------------
           STEP 4: Get values from current row
           ------------------------------------------------------
           gtk_tree_model_get():
             - Fetches column values from a given row (iter).
             - Syntax:
                 gtk_tree_model_get(model, &iter,
                                     column_index_1, &var1,
                                     column_index_2, &var2,
                                     ..., -1);

           Column mapping (based on how ListStore was created):
             0 → Product Name  (string)
             1 → Price         (float)
             2 → Stock         (int)
             3 → Description   (string)
        */
        gtk_tree_model_get(GTK_TREE_MODEL(global_store), &iter,
                           0, &name,   // Product Name
                           1, &price,  // Price
                           2, &stock,  // Stock
                           3, &desc,   // Description
                           -1);        // -1 marks end of list

        /* ------------------------------------------------------
           STEP 5: Write current product to the text file
           ------------------------------------------------------
           fprintf():
             - Works like printf(), but writes to a file instead of console.
             - Format:
                 "%s,%.2f,%d,%s\n"
                 → name, price (2 decimal places), stock, description

           This keeps file format CSV-like for easy parsing later.
        */
        fprintf(file, "%s,%.2f,%d,%s\n", name, price, stock, desc);

        /* ------------------------------------------------------
           STEP 6: Free memory allocated for strings
           ------------------------------------------------------
           g_free():
             - Frees memory for GTK-managed strings returned
               by gtk_tree_model_get().

           Important:
             - Each gtk_tree_model_get() call allocates memory for strings.
             - You must manually free them after use.
        */
        g_free(name);
        g_free(desc);

        /* ------------------------------------------------------
           STEP 7: Move to the next row in the ListStore
           ------------------------------------------------------
           gtk_tree_model_iter_next():
             - Moves the iterator (cursor) to the next row.
             - Returns TRUE if next row exists, FALSE if end reached.
        */
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(global_store), &iter);
    }

    /* ----------------------------------------------------------
       STEP 8: Close file
       ----------------------------------------------------------
       fclose():
         - Ensures that all buffered data is written to the file.
         - Frees system resources associated with the file.
    */
    fclose(file);
}



// ==========================================================
// Function: load_products_from_file()
// ----------------------------------------------------------
// PURPOSE:
// This function loads all product data from the file
// "products.txt" into the GTK ListStore (the table used by
// the manager's product list page).
//
// Each line of the file has this format:
//     ProductName,Price,Stock,Description
//
// If the file doesn’t exist, it adds one fallback product.
// ==========================================================
void load_products_from_file(GtkListStore *store) {
    /* ----------------------------------------------------------
       STEP 1: Try to open products.txt in read mode
       ----------------------------------------------------------
       fopen(filename, "r"):
         - Opens a file for reading.
         - Returns a FILE pointer if successful.
         - Returns NULL if file not found or permission denied.
    */
    FILE *file = fopen(PRODUCT_FILE, "r");

    // If file cannot be opened → use default data
    if (!file) {
        // g_printerr() prints messages to error console
        g_printerr("⚠️ Could not open %s. Using fallback data.\n", PRODUCT_FILE);

        /* ------------------------------------------------------
           gtk_list_store_append():
             - Adds a new empty row (record) at the end of the ListStore.

           GtkTreeIter:
             - Acts like a "cursor" pointing to that new row.
        */
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);

        /* ------------------------------------------------------
           gtk_list_store_set():
             - Fills the new row with data.
             - Syntax:
                 gtk_list_store_set(store, &iter,
                     column_index, value,
                     column_index, value,
                     ..., -1);
             - The -1 marks the end of the list.
        */
        gtk_list_store_set(store, &iter,
            0, "Apples (1 kg)",          // Product Name
            1, 120.50,                   // Price
            2, 25,                       // Stock
            3, "Fresh juicy apples",     // Description
            -1);
        return; // stop function since fallback data added
    }

    /* ----------------------------------------------------------
       STEP 2: Initialize file reading loop
       ----------------------------------------------------------
       fgets(line, sizeof(line), file):
         - Reads one line at a time from the file.
         - Stops when end-of-file (EOF) is reached.
       
       line[strcspn(line, "\n")] = 0:
         - Removes trailing newline '\n' character at end of each line.
         - strcspn() returns index of first '\n' (or 0 if not found).
    */
    char line[MAX_LINE];
    GtkTreeIter iter;

    while (fgets(line, sizeof(line), file)) {
        // remove newline at the end of the line
        line[strcspn(line, "\n")] = 0;

        /* ------------------------------------------------------
           strtok():
             - Splits the string into smaller parts ("tokens")
               using a delimiter (here → ',').

           Example:
             "Soap,25.00,50,Daily use"
             → Tokens: "Soap", "25.00", "50", "Daily use"
        */
        char *token = strtok(line, ",");
        if (!token) continue; // skip empty lines

        /* ------------------------------------------------------
           STEP 3: Prepare variables to store parsed values
           ------------------------------------------------------
           product[] and description[] are strings.
           price (double) and stock (int) store numeric data.
        */
        char product[128], description[256];
        double price = 0;
        int stock = 0;

        /* ------------------------------------------------------
           STEP 4: Extract each piece of information
           ------------------------------------------------------
           strncpy():
             - Copies up to 'n' characters safely into another string.
             - Ensures we don’t overflow the buffer.
        */
        strncpy(product, token, sizeof(product));
        product[sizeof(product) - 1] = '\0'; // ensure string ends with '\0'

        // Move to next token → Price
        token = strtok(NULL, ",");
        if (!token) continue;
        price = atof(token); // atof() converts string to double

        // Move to next token → Stock
        token = strtok(NULL, ",");
        if (!token) continue;
        stock = atoi(token); // atoi() converts string to int

        // Move to next token → Description
        token = strtok(NULL, ",");
        if (token)
            strncpy(description, token, sizeof(description)); // copy description
        else
            strcpy(description, "N/A"); // fallback if missing

        /* ------------------------------------------------------
           STEP 5: Add the parsed product to the GTK ListStore
           ------------------------------------------------------
           gtk_list_store_append():
             - Creates a new empty row in the table.

           gtk_list_store_set():
             - Fills each column with corresponding data:
                 column 0 → Product Name
                 column 1 → Price
                 column 2 → Stock
                 column 3 → Description
        */
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            0, product,
            1, price,
            2, stock,
            3, description,
            -1);
    }

    /* ----------------------------------------------------------
       STEP 6: Close file after reading
       ----------------------------------------------------------
       fclose():
         - Closes the opened file.
         - Releases system resources.
         - Ensures no memory leak or file lock remains.
    */
    fclose(file);
}

// ==========================================================
// Function: create_product_list()
// ----------------------------------------------------------
// PURPOSE:
// This function creates a responsive, scrollable, and 
// equally spaced table (GtkTreeView) to display product 
// information for the manager interface.
//
// The table has 4 columns:
//   1️⃣ Product Name
//   2️⃣ Price (₹)
//   3️⃣ Stock
//   4️⃣ Description
//
// Each column expands proportionally to cover the entire
// window width when resized.
// ==========================================================
GtkWidget* create_product_list(void) {
    GtkWidget *view;                  // The table widget itself
    GtkCellRenderer *renderer;        // Used to render text inside cells
    GtkTreeViewColumn *column;        // Represents each column
    PangoFontDescription *font_desc;  // Controls font style and size

    /* ----------------------------------------------------------
       STEP 1: Create the ListStore model
       ----------------------------------------------------------
       gtk_list_store_new():
         - Creates a new ListStore (table data model).
         - Each argument after the count defines a column type.

       Column format:
         0 → Product Name (string)
         1 → Price (float)
         2 → Stock (int)
         3 → Description (string)
    */
    global_store = gtk_list_store_new(4, 
                                      G_TYPE_STRING,  // Product name
                                      G_TYPE_FLOAT,   // Price
                                      G_TYPE_INT,     // Stock
                                      G_TYPE_STRING); // Description

    // Load data from products.txt into the model
    load_products_from_file(global_store);

    /* ----------------------------------------------------------
       STEP 2: Create the TreeView (table view)
       ----------------------------------------------------------
       gtk_tree_view_new_with_model():
         - Creates a new table linked to our data model (ListStore).
       global_view:
         - Saved globally for future reference (like updates).
    */
    view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(global_store));
    global_view = view;

    /* ----------------------------------------------------------
       STEP 3: Set font styling for all columns
       ----------------------------------------------------------
       pango_font_description_from_string():
         - Creates a font description for use in cell renderers.
         - "Sans 18" = clean modern sans-serif font at size 18.
    */
    font_desc = pango_font_description_from_string("Sans 18");

    /* ==========================================================
       COLUMN 1: Product
       ========================================================== */
    renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer,
        "font-desc", font_desc,  // apply font
        "xalign", 0.0,           // left-align text
        "ypad", 10,              // padding inside cell
        NULL);

    column = gtk_tree_view_column_new_with_attributes(
        "Product",   // Column header text
        renderer,    // Renderer for this column
        "text", 0,   // Bind to column 0 (Product name)
        NULL);

    // Allow flexible resizing
    gtk_tree_view_column_set_resizable(column, TRUE);
    gtk_tree_view_column_set_expand(column, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), column);

    /* ==========================================================
       COLUMN 2: Price (₹)
       ========================================================== */
    renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer,
        "font-desc", font_desc,
        "xalign", 1.0,   // right-align numbers
        "ypad", 10,
        NULL);

    column = gtk_tree_view_column_new_with_attributes(
        "Price (₹)", renderer, "text", 1, NULL);

    gtk_tree_view_column_set_resizable(column, TRUE);
    gtk_tree_view_column_set_expand(column, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), column);

    /* ==========================================================
       COLUMN 3: Stock
       ========================================================== */
    renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer,
        "font-desc", font_desc,
        "xalign", 0.5,   // center align stock count
        "ypad", 10,
        NULL);

    column = gtk_tree_view_column_new_with_attributes(
        "Stock", renderer, "text", 2, NULL);

    gtk_tree_view_column_set_resizable(column, TRUE);
    gtk_tree_view_column_set_expand(column, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), column);

    /* ==========================================================
       COLUMN 4: Description
       ========================================================== */
    renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer,
        "font-desc", font_desc,
        "xalign", 0.0,   // left-align text
        "ypad", 10,
        "wrap-width", 300, // wrap long text automatically
        "wrap-mode", PANGO_WRAP_WORD_CHAR,
        NULL);

    column = gtk_tree_view_column_new_with_attributes(
        "Description", renderer, "text", 3, NULL);

    gtk_tree_view_column_set_resizable(column, TRUE);
    gtk_tree_view_column_set_expand(column, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), column);

    /* ----------------------------------------------------------
       STEP 4: Configure responsiveness and visual settings
       ----------------------------------------------------------
       gtk_tree_view_set_headers_visible():
         - Show column headers.
       gtk_widget_set_hexpand()/set_vexpand():
         - Allow widget to stretch horizontally/vertically to fill window.
       gtk_tree_view_columns_autosize():
         - Automatically adjust widths when window resizes.
    */
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(view), TRUE);
    gtk_widget_set_hexpand(view, TRUE);
    gtk_widget_set_vexpand(view, TRUE);
    gtk_tree_view_columns_autosize(GTK_TREE_VIEW(view));

    /* ----------------------------------------------------------
       STEP 5: Cleanup and return
       ----------------------------------------------------------
       g_object_unref():
         - Decrease reference count to avoid memory leak.
       pango_font_description_free():
         - Free the font description structure.
    */
    pango_font_description_free(font_desc);
    g_object_unref(global_store);

    return view; // return the table to be packed in a container
}


// ==========================================================
// Function: product_dialog()
// ----------------------------------------------------------
// PURPOSE:
// Opens a pop-up dialog window that allows the manager to
// add or edit a product.
//
// Reused for both operations depending on `is_edit` flag.
//
// PARAMETERS:
//   parent  → The main manager window (used to center dialog)
//   name    → Product name (string pointer)
//   price   → Product price (double pointer)
//   stock   → Quantity in stock (int pointer)
//   desc    → Product description (string pointer)
//   is_edit → TRUE for editing, FALSE for adding new
//
// RETURNS:
//   TRUE  → if user clicked “Save”
//   FALSE → if user clicked “Cancel” or closed the dialog
// ==========================================================
gboolean product_dialog(GtkWindow *parent, char *name, double *price, int *stock, char *desc, gboolean is_edit) {

    /* ----------------------------------------------------------
       STEP 1: Create a GTK Dialog Window
       ----------------------------------------------------------
       gtk_dialog_new_with_buttons():
         - Creates a pop-up dialog box with custom buttons.
         - Parameters:
             title → dialog window title
             parent → attach dialog to parent window
             GTK_DIALOG_MODAL → disables parent until dialog closed
             "_Save" → adds a Save button (returns GTK_RESPONSE_OK)
             "_Cancel" → adds a Cancel button (returns GTK_RESPONSE_CANCEL)
    */
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        is_edit ? "Edit Product" : "Add Product", // dynamic title
        parent,                                   // parent window (manager UI)
        GTK_DIALOG_MODAL,                         // block parent until closed
        "_Save", GTK_RESPONSE_OK,
        "_Cancel", GTK_RESPONSE_CANCEL,
        NULL);

    // Set fixed dialog size
    gtk_window_set_default_size(GTK_WINDOW(dialog), 450, 350);

    /* ----------------------------------------------------------
       STEP 2: Create the Layout Grid
       ----------------------------------------------------------
       gtk_grid_new():
         - Creates a table-like layout with rows and columns.

       gtk_grid_set_row_spacing()/set_column_spacing():
         - Adds padding between cells.

       gtk_container_set_border_width():
         - Adds outer margin (space between grid and dialog edge).
    */
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 20);

    /* ----------------------------------------------------------
       STEP 3: Create Labels and Input Fields
       ----------------------------------------------------------
       gtk_label_new():
         - Creates static text labels.

       gtk_entry_new():
         - Creates text entry fields (user input boxes).

       gtk_widget_set_size_request():
         - Sets minimum width & height for widgets.
    */
    GtkWidget *lbl1 = gtk_label_new("Product:");
    GtkWidget *lbl2 = gtk_label_new("Price:");
    GtkWidget *lbl3 = gtk_label_new("Stock:");
    GtkWidget *lbl4 = gtk_label_new("Description:");

    GtkWidget *entry_name  = gtk_entry_new();
    GtkWidget *entry_price = gtk_entry_new();
    GtkWidget *entry_stock = gtk_entry_new();
    GtkWidget *entry_desc  = gtk_entry_new();

    gtk_widget_set_size_request(entry_name,  250, 35);
    gtk_widget_set_size_request(entry_price, 250, 35);
    gtk_widget_set_size_request(entry_stock, 250, 35);
    gtk_widget_set_size_request(entry_desc,  250, 35);

    /* ----------------------------------------------------------
       STEP 4: Pre-fill fields when editing an existing product
       ----------------------------------------------------------
       is_edit:
         - If TRUE → show current product details in entry boxes.
       gtk_entry_set_text():
         - Sets text content of an entry field.
       sprintf():
         - Converts numbers to string before putting into entry.
    */
    if (is_edit) {
        gtk_entry_set_text(GTK_ENTRY(entry_name), name);

        char tmp[64];
        sprintf(tmp, "%.2f", *price);
        gtk_entry_set_text(GTK_ENTRY(entry_price), tmp);

        sprintf(tmp, "%d", *stock);
        gtk_entry_set_text(GTK_ENTRY(entry_stock), tmp);

        gtk_entry_set_text(GTK_ENTRY(entry_desc), desc);
    }

    /* ----------------------------------------------------------
       STEP 5: Attach Widgets to the Grid
       ----------------------------------------------------------
       gtk_grid_attach():
         - Places widgets in grid cells.
         - Syntax: gtk_grid_attach(grid, widget, column, row, width, height)
         - Rows and columns start from 0.

       Example:
         lbl1 at row 0, column 0
         entry_name at row 0, column 1
    */
    gtk_grid_attach(GTK_GRID(grid), lbl1, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_name, 1, 0, 1, 1);

    gtk_grid_attach(GTK_GRID(grid), lbl2, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_price, 1, 1, 1, 1);

    gtk_grid_attach(GTK_GRID(grid), lbl3, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_stock, 1, 2, 1, 1);

    gtk_grid_attach(GTK_GRID(grid), lbl4, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_desc, 1, 3, 1, 1);

    /* ----------------------------------------------------------
       STEP 6: Add Grid to Dialog Box
       ----------------------------------------------------------
       gtk_dialog_get_content_area():
         - Returns the area inside the dialog for placing content.

       gtk_box_pack_start():
         - Adds the grid inside the dialog’s main container.
       gtk_widget_show_all():
         - Makes all widgets visible.
    */
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))),
                       grid, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);

    /* ----------------------------------------------------------
       STEP 7: Run Dialog and Wait for User Input
       ----------------------------------------------------------
       gtk_dialog_run():
         - Displays the dialog and waits until the user clicks
           a button or closes it.
         - Returns GTK_RESPONSE_OK or GTK_RESPONSE_CANCEL.
    */
    gint response = gtk_dialog_run(GTK_DIALOG(dialog));

    /* ----------------------------------------------------------
       STEP 8: Handle User Response
       ----------------------------------------------------------
       If user clicked “Save”, read the data from entry fields
       and return TRUE. Otherwise, return FALSE.
    */
    if (response == GTK_RESPONSE_OK) {
        // gtk_entry_get_text() → get typed text from entry box
        strcpy(name,  gtk_entry_get_text(GTK_ENTRY(entry_name)));
        *price = atof(gtk_entry_get_text(GTK_ENTRY(entry_price))); // atof → string to float
        *stock = atoi(gtk_entry_get_text(GTK_ENTRY(entry_stock))); // atoi → string to int
        strcpy(desc, gtk_entry_get_text(GTK_ENTRY(entry_desc)));

        // Destroy dialog after success
        gtk_widget_destroy(dialog);
        return TRUE;
    }

    // User pressed Cancel or closed dialog → discard changes
    gtk_widget_destroy(dialog);
    return FALSE;
}

// ==========================================================
// Section: Add / Edit / Delete Product Callbacks
// ----------------------------------------------------------
// PURPOSE:
// These functions handle button clicks for managing products.
// Each one is connected to a specific UI button in the
// Manager interface.
//
// 1️⃣ on_add_product()    → Adds a new product using dialog box
// 2️⃣ on_edit_product()   → Edits the selected product
// 3️⃣ on_delete_product() → Deletes the selected product
// ==========================================================


// ==========================================================
// 1️⃣ Add Product Callback
// ----------------------------------------------------------
// Triggered when the "Add Product" button is clicked.
// It opens the dialog, collects new data, and appends it to
// both the GTK ListStore and the "products.txt" file.
// ==========================================================
void on_add_product(GtkWidget *btn, gpointer win) {
    // Temporary variables to hold product details
    char name[128] = "", desc[256] = "";
    double price = 0;
    int stock = 0;

    /* ----------------------------------------------------------
       product_dialog():
         - Opens the Add Product dialog (is_edit = FALSE).
         - Returns TRUE if user clicks "Save".
         - Fills in variables 'name', 'price', 'stock', 'desc'.
    */
    if (product_dialog(GTK_WINDOW(win), name, &price, &stock, desc, FALSE)) {

        // GtkTreeIter: represents a single row in the ListStore
        GtkTreeIter iter;

        // Append (add) a new empty row to the product table
        gtk_list_store_append(global_store, &iter);

        // Fill the row with data from dialog
        gtk_list_store_set(global_store, &iter,
            0, name,   // Column 0 → Product name
            1, price,  // Column 1 → Price
            2, stock,  // Column 2 → Stock
            3, desc,   // Column 3 → Description
            -1);       // Terminator

        // Save updated table back to file
        rewrite_file_from_store();
    }
}



// ==========================================================
// 2️⃣ Edit Product Callback
// ----------------------------------------------------------
// Triggered when the "Edit Product" button is clicked.
// Opens the same dialog but in "edit" mode, pre-filled with
// current product details. If the user saves, updates both
// the table and the file.
// ==========================================================
void on_edit_product(GtkWidget *btn, gpointer win) {

    /* ----------------------------------------------------------
       STEP 1: Get the selected product row
       ----------------------------------------------------------
       gtk_tree_view_get_selection():
         - Returns the GtkTreeSelection object that handles row
           selections inside the product table.

       gtk_tree_selection_get_selected():
         - Checks if any row is currently selected.
         - If TRUE → stores selected row’s iterator in 'iter'.
    */
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(global_view));
    GtkTreeIter iter;

    if (gtk_tree_selection_get_selected(sel, NULL, &iter)) {

        // --- STEP 2: Extract current product values from model ---
        gchar *name, *desc;
        gfloat price;
        gint stock;

        gtk_tree_model_get(GTK_TREE_MODEL(global_store), &iter,
            0, &name,   // Product name
            1, &price,  // Price
            2, &stock,  // Stock
            3, &desc,   // Description
            -1);

        /* ----------------------------------------------------------
           STEP 3: Copy these into local editable variables
           (We use local buffers because GTK allocates new memory
           for strings, which we must later free using g_free()).
        */
        char new_name[128]; strcpy(new_name, name);
        char new_desc[256]; strcpy(new_desc, desc);
        double new_price = price;
        int new_stock = stock;

        /* ----------------------------------------------------------
           STEP 4: Open dialog in "edit" mode (is_edit = TRUE)
           Pre-filled with the selected product’s info.
        */
        if (product_dialog(GTK_WINDOW(win), new_name, &new_price, &new_stock, new_desc, TRUE)) {
            // User clicked Save → update this row in the table
            gtk_list_store_set(global_store, &iter,
                0, new_name,
                1, new_price,
                2, new_stock,
                3, new_desc,
                -1);

            // Update file after editing
            rewrite_file_from_store();
        }

        // Free dynamically allocated strings
        g_free(name);
        g_free(desc);
    } 
    else {
        /* ----------------------------------------------------------
           No row selected → show info dialog.
           gtk_message_dialog_new():
             - Creates an alert box.
             - Parameters:
                 GTK_WINDOW(win)   → parent window
                 GTK_DIALOG_MODAL  → block window until closed
                 GTK_MESSAGE_INFO  → blue “info” icon
                 GTK_BUTTONS_OK    → adds OK button
        */
        GtkWidget *dlg = gtk_message_dialog_new(
            GTK_WINDOW(win),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Please select a product to edit.");

        gtk_dialog_run(GTK_DIALOG(dlg));   // Wait for OK
        gtk_widget_destroy(dlg);           // Close dialog
    }
}



// ==========================================================
// 3️⃣ Delete Product Callback
// ----------------------------------------------------------
// Triggered when the "Delete Product" button is clicked.
// Deletes the currently selected row from both the table
// and the file. If no row selected, shows a warning dialog.
// ==========================================================
void on_delete_product(GtkWidget *btn, gpointer win) {

    // Get selection from the TreeView
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(global_view));
    GtkTreeIter iter;

    if (gtk_tree_selection_get_selected(sel, NULL, &iter)) {
        /* ----------------------------------------------------------
           gtk_list_store_remove():
             - Removes the selected row from ListStore (table model).
             - Automatically shifts rows up.
        */
        gtk_list_store_remove(global_store, &iter);

        // Save updated product list to file
        rewrite_file_from_store();
    } 
    else {
        // Show message if no product selected
        GtkWidget *dlg = gtk_message_dialog_new(
            GTK_WINDOW(win),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Please select a product to delete.");

        gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);
    }
}


// ==========================================================
// Function: on_logout_clicked()
// ----------------------------------------------------------
// PURPOSE:
// Handles the "Log Out" button click event for any user
// (Manager or Customer).
//
// When the user clicks "Log Out":
//   1️⃣ The function clears (destroys) the current screen
//       inside the main application window.
//   2️⃣ Then it reuses that same window to display the
//       login screen again (instead of creating a new one).
//
// PARAMETERS:
//   widget → The button that was clicked (GTK passes it automatically)
//   data   → The main GtkWindow pointer (passed manually when connecting signal)
//
// CONNECTED VIA:
//   g_signal_connect(logout_btn, "clicked", G_CALLBACK(on_logout_clicked), window);
// ==========================================================
void on_logout_clicked(GtkWidget *widget, gpointer data) {
    // ----------------------------------------------------------
    // STEP 1: Convert generic pointer (gpointer) to GtkWidget*
    // ----------------------------------------------------------
    // GTK passes event handlers a generic "gpointer" type to
    // allow flexible use. Here, it actually contains the main
    // window reference that we passed during signal connection.
    GtkWidget *window = GTK_WIDGET(data);

    /* ----------------------------------------------------------
       STEP 2: Remove the current page content
       ----------------------------------------------------------
       gtk_bin_get_child():
         - A GtkWindow is a "GtkBin" container, meaning it holds
           only ONE direct child (usually a layout like a VBox, Grid, etc).
         - This function retrieves that single child.

       gtk_widget_destroy():
         - Deletes a widget and all its children recursively.
         - Frees memory and removes it from display.
         - Safe to call even if child == NULL.
    */
    GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
    if (child)
        gtk_widget_destroy(child);

    /* ----------------------------------------------------------
       STEP 3: Redirect to Login Page
       ----------------------------------------------------------
       show_login_window():
         - Rebuilds the login UI inside the same window.
         - This avoids flicker and window recreation overhead.

       Reusing the same GtkWindow means:
         ✅ Window size & position stay consistent.
         ✅ No new process or main loop needed.
         ✅ Smooth transition between pages.
    */
    show_login_window(window);
}


// ==========================================================
// Function: show_product_page()
// ----------------------------------------------------------
// PURPOSE:
// Builds and displays the main Manager Page for the supermarket.
// It replaces the current window contents (like the login screen)
// with a vertical layout containing:
//
//   🧱  A product list table (scrollable)
//   🔘  Four control buttons: Add / Edit / Delete / Log Out
//
// PARAMETERS:
//   window → The main GTK application window.
// ==========================================================
void show_product_page(GtkWidget *window) {

    /* ----------------------------------------------------------
       STEP 1: Set Window Title
       ----------------------------------------------------------
       gtk_window_set_title():
         - Sets the text shown in the window’s title bar.
         - Parameters:
             GTK_WINDOW(window) → cast generic widget to GtkWindow*
             "Supermarket Checkout Simulator" → the title text
    */
    gtk_window_set_title(GTK_WINDOW(window), "Supermarket Checkout Simulator");

    /* ----------------------------------------------------------
       STEP 2: Remove any previous page from the window
       ----------------------------------------------------------
       gtk_bin_get_child():
         - A GtkWindow is a “GtkBin” container, meaning it can
           hold only one direct child (like a VBox or Grid).
         - This retrieves that child (if any).

       gtk_widget_destroy():
         - Deletes that child widget (and its children),
           clearing the window for a new layout.
    */
    GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
    if (child)
        gtk_widget_destroy(child);

    /* ----------------------------------------------------------
       STEP 3: Create the Main Vertical Box Layout
       ----------------------------------------------------------
       gtk_box_new():
         - Creates a flexible layout container.
         - Parameters:
             GTK_ORIENTATION_VERTICAL → stacks widgets top-to-bottom
             20 → spacing (pixels) between each child

       gtk_container_set_border_width():
         - Adds padding around the edges (like CSS margin).
    */
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 20);

    /* ----------------------------------------------------------
       STEP 4: Create the Scrollable Product Table
       ----------------------------------------------------------
       gtk_scrolled_window_new():
         - Adds scrollbars automatically when content is large.
         - Parameters (NULL, NULL) → use default adjustments.

       create_product_list():
         - Custom function that builds the product table
           (GtkTreeView + ListStore).

       gtk_widget_set_hexpand()/vexpand():
         - Allow widget to expand and fill extra space
           horizontally & vertically.

       gtk_container_add():
         - Puts the product table inside the scroll container.
    */
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *view = create_product_list();
    gtk_widget_set_hexpand(view, TRUE);
    gtk_widget_set_vexpand(view, TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), view);

    /* ----------------------------------------------------------
       STEP 5: Create the Button Bar (Horizontal Box)
       ----------------------------------------------------------
       gtk_box_new():
         - Creates a horizontal container for buttons.
         - Spacing = 15px between each button.
    */
    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);

    /* ----------------------------------------------------------
       STEP 6: Create Control Buttons
       ----------------------------------------------------------
       gtk_button_new_with_label():
         - Creates buttons with visible text labels.
         - Parameters: label text (string)
    */
    GtkWidget *add_btn    = gtk_button_new_with_label("Add");
    GtkWidget *edit_btn   = gtk_button_new_with_label("Edit");
    GtkWidget *del_btn    = gtk_button_new_with_label("Delete");
    GtkWidget *logout_btn = gtk_button_new_with_label("Log Out");

    /* ----------------------------------------------------------
       STEP 7: Set Button Sizes
       ----------------------------------------------------------
       gtk_widget_set_size_request():
         - Defines minimum width & height (in pixels)
         - Ensures consistent button dimensions.
    */
    gtk_widget_set_size_request(add_btn,    140, 55);
    gtk_widget_set_size_request(edit_btn,   140, 55);
    gtk_widget_set_size_request(del_btn,    140, 55);
    gtk_widget_set_size_request(logout_btn, 160, 55);

    /* ----------------------------------------------------------
       STEP 8: Connect Button Click Signals
       ----------------------------------------------------------
       g_signal_connect():
         - Connects a button’s signal (like “clicked”) to
           a callback function.

         Parameters:
           1️⃣ Widget to monitor (button)
           2️⃣ Signal name (like "clicked")
           3️⃣ Callback function (function pointer)
           4️⃣ User data (passed to callback → here, 'window')

         So:
           - Add button  → calls on_add_product()
           - Edit button → calls on_edit_product()
           - Delete button → calls on_delete_product()
           - Logout button → calls on_logout_clicked()
    */
    g_signal_connect(add_btn,    "clicked", G_CALLBACK(on_add_product), window);
    g_signal_connect(edit_btn,   "clicked", G_CALLBACK(on_edit_product), window);
    g_signal_connect(del_btn,    "clicked", G_CALLBACK(on_delete_product), window);
    g_signal_connect(logout_btn, "clicked", G_CALLBACK(on_logout_clicked), window);

    /* ----------------------------------------------------------
       STEP 9: Add Buttons to the Horizontal Button Box
       ----------------------------------------------------------
       gtk_box_pack_start():
         - Adds a widget to the beginning (left side) of the box.
         - Parameters:
             FALSE → don’t expand horizontally
             FALSE → don’t fill available space
             0     → no extra padding

       gtk_box_pack_end():
         - Adds widget at the end (right side) of box.
         - Used here to align Logout button to the far right.
    */
    gtk_box_pack_start(GTK_BOX(btn_box), add_btn,  FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), edit_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), del_btn,  FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(btn_box),   logout_btn, FALSE, FALSE, 0);

    /* ----------------------------------------------------------
       STEP 10: Add Components to the Main Layout (vbox)
       ----------------------------------------------------------
       gtk_box_pack_start():
         - Adds scrollable product table first (fills most of space)
       gtk_box_pack_end():
         - Adds the button bar at the bottom.
    */
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(vbox), btn_box, FALSE, FALSE, 10);

    /* ----------------------------------------------------------
       STEP 11: Attach Layout to Window and Display
       ----------------------------------------------------------
       gtk_container_add():
         - Adds vbox (the main layout) as the window’s child.
       gtk_widget_show_all():
         - Makes every widget visible on screen.
    */
    gtk_container_add(GTK_CONTAINER(window), vbox);
    gtk_widget_show_all(window);
}




