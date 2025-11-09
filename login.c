#include "ui.h" // includes all functions declarations
#include <string.h> // for string operations(strcpy,strcmp)
#include <stdlib.h> // for standard library functions
#include <stdio.h>   // for FILE , fopen , fprintf , fgets , fclose
#include <gtk/gtk.h> // For GTK widgets, dialogs, signals, etc.
// #include = "Copy the code from these files"

#define USER_FILE "users.txt" // Creates a constant for the filename
#define MAX_LINE 256 // Maximum length for a line of text
// #define = "Create a shortcut name for a value"

typedef struct {
    GtkWidget *window;
    GtkWidget *username_entry;
    GtkWidget *password_entry;
} LoginWidgets;

/*
 ==========================================================
   Validate login from users.txt
 ==========================================================
*/
/*
 ==========================================================
   Function: validate_user()
   ----------------------------------------------------------
   PURPOSE:
   This function checks if the entered username and password
   match any record in the "users.txt" file.

   Each line in users.txt looks like:
       username,password,role

   If a match is found, the user's role ("admin" or "customer")
   is returned. Otherwise, NULL is returned.

   PARAMETERS:
     const char *username → The username entered by user
     const char *password → The password entered by user

   RETURNS:
     const char* → The user's role ("admin"/"customer")
                   or NULL if login fails.
 ==========================================================
*/

const char* validate_user(const char *username, const char *password) {

    /* ----------------------------------------------------------
       STEP 1: Open the users.txt file for reading
       ----------------------------------------------------------
       FILE *file:
         - Declares a file pointer that will be used to access the file.

       fopen(filename, mode):
         - Opens the specified file.
         - "r" → read-only mode.
           (The file must already exist.)

       Returns:
         - FILE* (valid handle) if successful.
         - NULL if file not found or cannot be opened.
    */
    FILE *file = fopen(USER_FILE, "r");
    
    if (!file) {
        // g_printerr() is like printf() but prints to standard error (useful for warnings)
        g_printerr("⚠️ Could not open %s\n", USER_FILE);
        return NULL; // Return NULL if file could not be opened
    }

    /* ----------------------------------------------------------
       STEP 2: Prepare buffers to hold data
       ----------------------------------------------------------
       static char role[64]:
         - A static array to store the user's role (e.g., "admin").
         - static → retains its value even after function exits,
           so we can safely return it as a pointer.

       char line[MAX_LINE]:
         - A temporary buffer for reading one line from the file.
         - MAX_LINE defined as 256 (safe enough for a CSV line).
    */
    static char role[64];
    char line[MAX_LINE];

    /* ----------------------------------------------------------
       STEP 3: Read file line-by-line
       ----------------------------------------------------------
       fgets(destination, size, file):
         - Reads one line at a time (until newline '\n').
         - Returns NULL when end of file is reached.

       while(fgets(...)):
         - Loops through each line in users.txt.
    */
    while (fgets(line, sizeof(line), file)) {

        /* ------------------------------------------------------
           Remove newline character at the end of each line
           ------------------------------------------------------
           strcspn(string, "\n"):
             - Finds the index of the first '\n' character.
           line[index] = 0:
             - Replaces '\n' with null terminator → removes it.
        */
        line[strcspn(line, "\n")] = 0;

        /* ------------------------------------------------------
           STEP 4: Split line into tokens (username, password, role)
           ------------------------------------------------------
           strtok(string, delimiter):
             - Splits a string into pieces (tokens) separated by commas.
             - First call: pass the full line.
             - Next calls: pass NULL to continue from where it left off.
           Example:
             "john,1234,customer"
               → token1 = "john"
               → token2 = "1234"
               → token3 = "customer"
        */
        char *token = strtok(line, ",");
        if (!token) continue; // skip empty line

        char file_user[64], file_pass[64], file_role[64];

        // Copy first token (username) to file_user safely
        strncpy(file_user, token, sizeof(file_user));
        file_user[sizeof(file_user) - 1] = '\0'; // ensures null-termination

        // Second token → password
        token = strtok(NULL, ",");
        if (!token) continue;
        strncpy(file_pass, token, sizeof(file_pass));
        file_pass[sizeof(file_pass) - 1] = '\0';

        // Third token → role
        token = strtok(NULL, ",");
        if (!token) continue;
        strncpy(file_role, token, sizeof(file_role));
        file_role[sizeof(file_role) - 1] = '\0';

        /* ------------------------------------------------------
           STEP 5: Trim trailing spaces from each string
           ------------------------------------------------------
           for loop (backwards):
             - Checks if last character is a space (' ').
             - Replaces it with '\0' to remove it.
           Why:
             - Prevents false mismatches due to whitespace
               (e.g. "admin " ≠ "admin").
        */
        for (int i = strlen(file_user) - 1; i >= 0 && file_user[i] == ' '; i--)
            file_user[i] = 0;
        for (int i = strlen(file_pass) - 1; i >= 0 && file_pass[i] == ' '; i--)
            file_pass[i] = 0;
        for (int i = strlen(file_role) - 1; i >= 0 && file_role[i] == ' '; i--)
            file_role[i] = 0;

        /* ------------------------------------------------------
           STEP 6: Compare entered credentials with file data
           ------------------------------------------------------
           strcmp(str1, str2):
             - Compares two strings.
             - Returns:
                 0 → identical
                 >0 → str1 > str2 alphabetically
                 <0 → str1 < str2 alphabetically

           Here:
             - Checks if both username and password match.
        */
        if (strcmp(username, file_user) == 0 && strcmp(password, file_pass) == 0) {
            // If match found, copy the role to static memory
            strcpy(role, file_role);

            // Close file since we’re done reading
            fclose(file);

            // Debug print (optional)
            printf("%s", role);

            // Return pointer to the role string
            return role;
        }
    }

    /* ----------------------------------------------------------
       STEP 7: No match found → close file and return NULL
       ----------------------------------------------------------
       fclose():
         - Closes the open file to free system resources.
       return NULL:
         - Indicates that the login failed.
    */
    fclose(file);
    return NULL;
}


/*
 ==========================================================
   Function: on_login_clicked()
   ----------------------------------------------------------
   PURPOSE:
   This function runs whenever the "Login" button is clicked.

   It performs the following steps:
     ✅ Reads the username & password entered by the user.
     ✅ Calls validate_user() to check credentials.
     ✅ If correct → redirects user to proper dashboard.
     ✅ If incorrect → shows error dialog.

   PARAMETERS:
     GtkWidget *widget → The button that triggered the event.
     gpointer data → Pointer to extra data passed during signal connection.
 ==========================================================
*/

void on_login_clicked(GtkWidget *widget, gpointer data) {
    /*
     ## Parameters explained:
     - GtkWidget *widget → refers to the actual GTK button that was clicked.
     - gpointer data → is a general-purpose pointer (like void*) that can store
       any kind of data. Here it stores a pointer to our LoginWidgets struct.
     */

    // STEP 1️⃣: Retrieve all login-related widgets from the structure
    LoginWidgets *widgets = (LoginWidgets *)data;
    /*
      - We cast 'data' (a void pointer) to LoginWidgets*.
      - 'LoginWidgets' is a struct containing:
            GtkWidget *window;
            GtkWidget *username_entry;
            GtkWidget *password_entry;
      - So 'widgets' is now our remote control for accessing those widgets.
    */

    // STEP 2️⃣: Get text entered by user into the username and password boxes
    const char *username = gtk_entry_get_text(GTK_ENTRY(widgets->username_entry));
    const char *password = gtk_entry_get_text(GTK_ENTRY(widgets->password_entry));
    /*
      gtk_entry_get_text():
        → Fetches whatever text the user typed into a GtkEntry widget.

      Parameters:
        GTK_ENTRY(widget) → converts generic widget to GtkEntry type.
      Returns:
        const char* → the text currently in that entry box.

      Note:
        The returned pointer is managed by GTK. Don’t free it manually!
    */

    // STEP 3️⃣: Validate entered credentials using backend logic
    const char *role = validate_user(username, password);
    /*
      validate_user():
        → Opens users.txt and compares username/password.
        → Returns "manager", "customer", or NULL if invalid.
    */

    // STEP 4️⃣: If credentials are correct → role is not NULL
    if (role) {
        g_print("✅ Login success for %s (role: %s)\n", username, role);
        GtkWidget *window = widgets->window; // get main window pointer

        /* ----------------------------------------------------------
           STEP 5: Remove the login UI (grid) to make space for new page
           ----------------------------------------------------------
           gtk_bin_get_child():
             - Returns the one and only child inside a GtkWindow
               (usually the grid or box layout of the login page).

           gtk_widget_destroy():
             - Deletes that widget (and its children).
             - This clears the current page completely.

           Why:
             - Before switching to another screen (Manager/Customer),
               we need to clear the login page from the window.
        */
        GtkWidget *child = gtk_bin_get_child(GTK_BIN(window));
        if (child)
            gtk_widget_destroy(child);

        /* ----------------------------------------------------------
           STEP 6: Decide what page to load next
           ----------------------------------------------------------
           strcmp():
             - Compares the user’s role to known roles ("manager"/"customer").
             - Returns 0 if they match.

           If role == "manager" → load Manager (Product) page
           If role == "customer" → load Customer (Shopping) page
        */
        if (strcmp(role, "manager") == 0) {

            // ✅ Manager Login
            show_product_page(window);
            /*
              show_product_page():
                - Builds and displays the manager's dashboard UI.
                - Lists all products and allows editing/adding/deleting.
                - Reuses the same window, now with a new layout.
            */

        } else if (strcmp(role, "customer") == 0) {

            // ✅ Customer Login
            show_customer_page(window);
            free(widgets);
            /*
              show_customer_page():
                - Displays the customer’s shopping interface.
                - Allows adding items to cart, viewing products, etc.
            */

            /* ------------------------------------------------------
               STEP 7: Show a "Login Success" popup
               ------------------------------------------------------
               gtk_message_dialog_new():
                 - Creates a popup dialog with an info or error message.

                 Parameters:
                   GTK_WINDOW(window) → parent window (modal link)
                   GTK_DIALOG_MODAL   → ensures user must close it first
                   GTK_MESSAGE_INFO   → info-type dialog (blue icon)
                   GTK_BUTTONS_OK     → single “OK” button
                   Message → the text shown in dialog

               gtk_window_set_title():
                 - Sets dialog window title bar text.

               gtk_dialog_run():
                 - Displays dialog and waits for user to click OK.
                 - Blocks program execution until response received.

               gtk_widget_destroy():
                 - Deletes dialog after closing (frees memory).
            */
            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(window),
                                                    GTK_DIALOG_MODAL,
                                                    GTK_MESSAGE_INFO,
                                                    GTK_BUTTONS_OK,
                                                    "Logged in as '%s' (no specific page assigned)", role);
            gtk_window_set_title(GTK_WINDOW(msg), "Login Success");
            gtk_dialog_run(GTK_DIALOG(msg));
            gtk_widget_destroy(msg);
        }
    }
    else {
        /* ----------------------------------------------------------
           STEP 8: If credentials are invalid → show error dialog
           ----------------------------------------------------------
           Similar to above, but uses GTK_MESSAGE_ERROR to show red warning.
        */
        GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(widgets->window),
                                                GTK_DIALOG_MODAL,
                                                GTK_MESSAGE_ERROR,
                                                GTK_BUTTONS_OK,
                                                "Invalid username or password!");
        gtk_window_set_title(GTK_WINDOW(dlg), "Login Failed");
        gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);
    }
    
}


// ==========================================================
// Function: show_login_window()
// ----------------------------------------------------------
// PURPOSE:
// This function creates the Login Window (or reuses an existing
// one) for the Supermarket System. It displays:
//   - A title label
//   - Username and password fields
//   - A login button
//
// It uses a GtkGrid layout to align widgets in a table-like format.
//
// PARAMETERS:
//   GtkWidget *existing_window → 
//       If NULL → creates a new main window
//       If not NULL → clears and reuses existing window
// ==========================================================
void show_login_window(GtkWidget *existing_window) {
    GtkWidget *window, *grid, *username_entry, *password_entry, *login_btn, *title_label;

    /* ----------------------------------------------------------
       STEP 1: Create or reuse main GTK window
       ----------------------------------------------------------
       if (existing_window)
         → reuse the same window (for log out / return to login)
       else
         → create a new top-level GTK window
       
       gtk_window_new():
         - Creates a new application window.
         - GTK_WINDOW_TOPLEVEL means it’s a top-level window (main app).
    */
    if (existing_window)
        window = existing_window;
    else
        window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    /* ----------------------------------------------------------
       STEP 2: Basic window configuration
       ----------------------------------------------------------
       gtk_window_set_title():
         - Sets the title text shown in window’s title bar.
       gtk_window_set_default_size():
         - Defines initial window size in pixels (width, height).
       gtk_container_set_border_width():
         - Adds padding between window border and its child widget.
    */
    gtk_window_set_title(GTK_WINDOW(window), "Login - Supermarket System");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 800);
    gtk_container_set_border_width(GTK_CONTAINER(window), 30);

    /* ----------------------------------------------------------
       STEP 3: Close behavior (when user clicks X)
       ----------------------------------------------------------
       g_signal_connect():
         - Connects a signal (event) to a callback function.
         - Here, “destroy” event means the window is being closed.
         - gtk_main_quit → ends the GTK main loop and closes the app.

       Parameters:
         1️⃣ widget that emits signal (window)
         2️⃣ signal name ("destroy")
         3️⃣ callback (G_CALLBACK(gtk_main_quit))
         4️⃣ user data (NULL since not needed)
    */
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    /* ----------------------------------------------------------
       STEP 4: Create layout manager (Grid)
       ----------------------------------------------------------
       gtk_grid_new():
         - Creates a grid layout widget, like a table.
           You can place widgets in rows and columns.

       gtk_widget_set_halign()/set_valign():
         - Aligns the grid inside its parent container.
           GTK_ALIGN_CENTER → centers the grid.

       gtk_grid_set_row_spacing()/set_column_spacing():
         - Sets spacing (in pixels) between rows/columns.
    */
    grid = gtk_grid_new();
    gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(grid, GTK_ALIGN_CENTER);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 25);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 20);

    /* ----------------------------------------------------------
       STEP 5: Create title label
       ----------------------------------------------------------
       gtk_label_new(NULL):
         - Creates a new empty label.

       gtk_label_set_markup():
         - Sets the label text using Pango markup for styling.
         - Supports attributes like:
           font='32' → font size
           weight='bold' → bold text
           underline='single' → adds underline
    */
    title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label),
        "<span font='32' weight='bold' underline='single'>Supermarket Login</span>");

    /* ----------------------------------------------------------
       STEP 6: Username section
       ----------------------------------------------------------
       gtk_label_new("Username:"):
         - Creates a simple label with visible text.

       gtk_entry_new():
         - Creates an empty single-line text box for input.

       gtk_entry_set_placeholder_text():
         - Shows gray hint text when the field is empty.

       gtk_widget_set_size_request():
         - Sets the minimum width and height of the entry box.
    */
    GtkWidget *user_label = gtk_label_new("Username:");
    username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(username_entry), "Enter username");
    gtk_widget_set_size_request(username_entry, 400, 50);

    /* ----------------------------------------------------------
       STEP 7: Password section
       ----------------------------------------------------------
       gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE):
         - Masks typed characters with dots (•••).
         - Common for password inputs.
    */
    GtkWidget *pass_label = gtk_label_new("Password:");
    password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(password_entry), "Enter password");
    gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE);
    gtk_entry_set_invisible_char(GTK_ENTRY(password_entry), g_utf8_get_char("•"));

    gtk_entry_set_input_purpose(GTK_ENTRY(password_entry), GTK_INPUT_PURPOSE_PASSWORD);  gtk_widget_set_size_request(password_entry, 400, 50);

    /* ----------------------------------------------------------
       STEP 8: Login button
       ----------------------------------------------------------
       gtk_button_new_with_label():
         - Creates a button widget with visible label text.

       gtk_widget_set_size_request():
         - Makes the button larger for better aesthetics.
    */
    login_btn = gtk_button_new_with_label("Login");
    gtk_widget_set_size_request(login_btn, 200, 60);

    /* ----------------------------------------------------------
       STEP 9: Connect button click signal to callback
       ----------------------------------------------------------
       malloc():
         - Dynamically allocates memory for the LoginWidgets struct.

       This struct holds:
         - The main window
         - The username entry
         - The password entry

       g_signal_connect():
         - When login button is clicked → call on_login_clicked().
         - Passes “widgets” struct as user data to callback.
    */
    LoginWidgets *widgets = malloc(sizeof(LoginWidgets));
    widgets->window = window;
    widgets->username_entry = username_entry;
    widgets->password_entry = password_entry;

    g_signal_connect(login_btn, "clicked", G_CALLBACK(on_login_clicked), widgets);

    /* ----------------------------------------------------------
       STEP 🔟: Add widgets to grid layout
       ----------------------------------------------------------
       gtk_grid_attach():
         - Places a widget at specific row/column position.
         - Syntax:
           gtk_grid_attach(grid, widget, column, row, width, height)

       Example:
         (0,0,2,1) → start at col 0, row 0, span 2 columns, 1 row.
    */
    gtk_grid_attach(GTK_GRID(grid), title_label,     0, 0, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), user_label,      0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), username_entry,  1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), pass_label,      0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), password_entry,  1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), login_btn,       0, 3, 2, 1);

    /* ----------------------------------------------------------
       STEP 11: Add grid to window and show everything
       ----------------------------------------------------------
       gtk_container_add():
         - Adds the grid layout as the main child of the window.

       gtk_widget_show_all():
         - Makes the entire UI visible on the screen.
    */
    gtk_container_add(GTK_CONTAINER(window), grid);
    gtk_widget_show_all(window);
}
