#define GDK_WINDOWING_WAYLAND
#include <gdk/wayland/gdkwayland.h>
#include <gtk/gtk.h>
#include <gtk4-layer-shell/gtk4-layer-shell.h>
#include <wayland-client.h>
#include "wlr-output-management-unstable-v1-client-protocol.h"

#include <string>
#include <vector>
#include <memory>
//plxwm_ctrl *my_ctrl_proxy = nullptr;

/*

*/

zwlr_output_manager_v1 *manager = nullptr;
uint32_t current_serial = 0;

struct ModeInfo {
    int width, height, refresh;
    struct zwlr_output_mode_v1* mode_proxy;
};

struct HeadInfo {
    std::string name;
    std::vector<ModeInfo> modes;
    struct zwlr_output_head_v1* head_proxy;
};

HeadInfo head_context;

FILE *fp;

ModeInfo *modeContext = nullptr;

std::vector<std::unique_ptr<ModeInfo>> modes;

GMenu *menu_model = nullptr;
GtkWindow *window = nullptr;

struct UserData {
    
};


static void on_menu_action(GSimpleAction *action, GVariant *parameter, gpointer user_data) {
    GtkWindow *parent_window = window; //GTK_WINDOW(user_data);
    
    const char *name = g_action_get_name(G_ACTION(action));
    printf("Selected Menu Item Action: %s\n", name);

    if (strstr(name, "mode") == name) {
        char fn[255];
        sprintf(fn, "/tmp/test-%d.log", time(NULL));

        fp = fopen(fn, "wb");

        fprintf(fp, "SELECTED ITEM: %d\n", ((size_t)user_data) - 1); fflush(fp);
        ModeInfo *mode = (ModeInfo *)modes[((size_t)user_data) - 1].get();

        fprintf(fp, "SETTING MODE FROM MENU: %d x %d\n", mode->width, mode->height); fflush(fp);

        auto* config = zwlr_output_manager_v1_create_configuration(manager, current_serial);
        
        fprintf(fp, "THREE\n"); fflush(fp);

        HeadInfo head;
        ModeInfo selected_mode;

        // 2. Add the "head" to the config and set the mode
        auto* config_head = zwlr_output_configuration_v1_enable_head(config, head_context.head_proxy);
        fprintf(fp, "ENABLE HEAD: %p - %p\n", config, head_context.head_proxy); fflush(fp);
        zwlr_output_configuration_head_v1_set_mode(config_head, mode->mode_proxy);
        fprintf(fp, "SET HEAD: %p\n", mode->mode_proxy); fflush(fp);
        
        // 3. Apply it!
        zwlr_output_configuration_v1_apply(config);

        fprintf(fp, "APPLY HEAD\n"); fflush(fp);
        fclose(fp);
        return;
    } else {
        printf("NOT MODE: %s\n", name);
    }

    if (strcmp(name, "logout") == 0) {
        printf("CALLING LOGOUT\n");
        //plxwm_ctrl_logout(my_ctrl_proxy);
        return;
    }

    // 1. Create the Alert Dialog
    GtkAlertDialog *dialog = gtk_alert_dialog_new("Menu Selection");
    
    // 2. Set the descriptive text (the "body" of the message)
    char *message = g_strdup_printf("You selected the %s option.", name);
    gtk_alert_dialog_set_detail(dialog, message);
    
    // 3. Show the dialog
    // This is non-blocking (async), so the rest of your panel stays responsive
    gtk_alert_dialog_choose(dialog, parent_window, NULL, NULL, NULL);

    // Cleanup the temporary string
    g_free(message);
    g_object_unref(dialog);

    
}

void addMenu(const char *name, ModeInfo *mode) {

    // This tells the menu to look for the action on the Window object
    char *detailed_action = g_strdup_printf("win.%s", name);
    g_menu_append(menu_model, name, detailed_action);
    g_free(detailed_action);

    GSimpleAction *action = g_simple_action_new(name, NULL);
    g_simple_action_set_enabled(action, TRUE);
    g_signal_connect(action, "activate", G_CALLBACK(on_menu_action), (void *)modes.size());
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(action));

    printf("ADD MENU TO %p - %d - %d x %d\n", menu_model, modes.size(), mode->width, mode->height);

}

static const struct zwlr_output_mode_v1_listener mode_listener = {
    .size = [](void *data, struct zwlr_output_mode_v1 *mode, int32_t width, int32_t height) {
        fprintf(fp, "mode_listener.size\n"); fflush(fp);
        auto* info = static_cast<ModeInfo*>(data);
        info->width = width;
        info->height = height;
        info->mode_proxy = mode;

        fprintf(fp, "MODE_LISTENER: %d/%d\n", width, height); fflush(fp);

        if (width > 1024) {
            modeContext = info;
            fprintf(fp, "FOUND MODE\n");
        }

    },
    .refresh = [](void *data, struct zwlr_output_mode_v1 *mode, int32_t refresh) {
        fprintf(fp, "mode_listener.refresh SIZE: %d\n", refresh); fflush(fp);
        auto* info = static_cast<ModeInfo*>(data);
        info->refresh = refresh;


        if (info->width > 1024) {
            printf("A\n");
            auto mi = std::make_unique<ModeInfo>();
            printf("B\n");
            mi->height = info->height;
            mi->width = info->width;
            mi->refresh = info->refresh;
            mi->mode_proxy = info->mode_proxy;
            printf("C\n");
            printf("D\n");

            char name[255];
            sprintf(name, "mode-%dx%d-%d", info->width, info->height, info->refresh);
            addMenu(name, mi.get());

            printf("E\n");
            modes.push_back(std::move(mi));

            printf("SHOULD HAVE ADDED MENU\n");
        }
    },
    .preferred = [](void *data, struct zwlr_output_mode_v1 *mode) {
        // This mode is the one the monitor "wants" to run at
        // You could use this to bold the text in your GTK menu
    },
    .finished = [](void *data, struct zwlr_output_mode_v1 *mode) {
        // Cleanup if the mode is no longer supported
        //zwlr_output_mode_v1_destroy(mode);
    }
};

static const struct zwlr_output_head_v1_listener head_listener = {
    .name = [](void *data, auto *head, const char *name) {
        fprintf(fp, "Monitor Name: %s\n", name); fflush(fp);
    },
    .description = [](void *data, auto *head, const char *desc) {},
    .physical_size = [](void *data, auto *head, int32_t w, int32_t h) {},
    .mode = [](void *data, auto *head, struct zwlr_output_mode_v1 *mode) {
        // Here is a new resolution for this monitor!
        // You MUST attach another listener to this 'mode' object 
        // to get the actual Width x Height.
        zwlr_output_mode_v1_add_listener(mode, &mode_listener, data);
    },
    .enabled = [](void *data, auto *head, int32_t enabled) {},
    .current_mode = [](void *data, auto *head, struct zwlr_output_mode_v1 *mode) {
        // This tells you which mode is active right now
    },
    .position = [](void *data, auto *head, int32_t x, int32_t y) {},
    .transform = [](void *data, auto *head, int32_t transform) {},
    .scale = [](void *data, auto *head, wl_fixed_t scale) {},
    .finished = [](void *data, auto *head) {
        //zwlr_output_head_v1_destroy(head);
    }
};

static const struct zwlr_output_manager_v1_listener manager_listener = {
    // Note: the third param is a pointer to the 'head' object, not an ID
    .head = [](void *data, struct zwlr_output_manager_v1 *mgr, struct zwlr_output_head_v1 *head) {
        // 1. You now have the 'head' proxy. 
        // 2. You MUST attach a listener to this 'head' to get its name and modes.
        printf("New output head detected: %p\n", (void*)head); fflush(fp);
        
        head_context.head_proxy = head;

        // head_context is where you'll store resolutions for this specific monitor
        zwlr_output_head_v1_add_listener(head, &head_listener, &head_context);
    },
    .done = [](void *data, struct zwlr_output_manager_v1 *mgr, uint32_t serial) {
        // This part was correct, just ensure types match
        // current_serial = serial;
        current_serial = serial;
        fprintf(fp, "Output Manager is done. Current serial: %d\n", serial); fflush(fp);
    },
    .finished = [](void *data, struct zwlr_output_manager_v1 *mgr) {
        fprintf(fp, "Finished\n"); fflush(fp);
        // Cleanup
    }
};


static void registry_handle_global(void *data, struct wl_registry *registry,
                                   uint32_t name, const char *interface, uint32_t version) {
    //auto* self = static_cast<OutputManagerClient*>(data);

    if (strcmp(interface, "zwlr_output_manager_v1") == 0) {
        manager = (zwlr_output_manager_v1*)wl_registry_bind(
            registry, name, &zwlr_output_manager_v1_interface, 1);
        
        // Now we attach listeners to the manager to hear about monitors
        // (I'll show the listeners below)
        zwlr_output_manager_v1_add_listener(manager, &manager_listener, data);

        printf("Registered Manager\n");
    } else {
        printf("NOTIT: %s\n", interface);
    }
}

/*(
static void registry_handle_global(void *data, struct wl_registry *registry,
                                   uint32_t name, const char *interface, uint32_t version) {
    if (strcmp(interface, plxwm_ctrl_interface.name) == 0) {
        my_ctrl_proxy = (struct plxwm_ctrl *)wl_registry_bind(
            registry, name, &plxwm_ctrl_interface, 1);
        printf("Panel: Found and bound to plxwm_ctrl!\n");
    }
}
*/

static const struct wl_registry_listener registry_listener = {
    .global = registry_handle_global,
    .global_remove = [](void*, wl_registry*, uint32_t) {}, // Ignore removals for now
};

// Action callback for menu items
static void on_menu_action_old(GSimpleAction *action, GVariant *parameter, gpointer user_data) {
    const char *name = g_action_get_name(G_ACTION(action));
    printf("Selected Menu Item Action: %s\n", name);

}


static void on_launch_clicked(GtkButton *button, gpointer user_data) {
    const char *command = (const char *)user_data;
    GError *error = NULL;
    if (!g_spawn_command_line_async(command, &error)) {
        g_printerr("Error launching %s: %s\n", command, error->message);
        g_error_free(error);
    }
}

static void activate(GtkApplication* app, gpointer user_data) {
    // 1. Create the Window
    window = GTK_WINDOW(gtk_application_window_new(app));

    // Layer Shell Setup (GTK4 version)
    gtk_layer_init_for_window(window);
    //gtk_layer_set_layer(window, GTK_LAYER_SHELL_LAYER_TOP);
    //gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
    //gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
    //gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);

    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_TOP, FALSE);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);

    gtk_layer_auto_exclusive_zone_enable(window);

    // Required for menus to work in most compositors
    // This allows the panel to take focus when needed (like for menus)
    gtk_layer_set_keyboard_mode(window, GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND);


    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_window_set_child(window, box);

    // --- 2. Create the Menu Model ---
    menu_model = g_menu_new();
    const char *items[] = {"Settings", "Terminal", "Files", "Browser", "A", "Logout"};
    const char *actions[] = {"settings", "terminal", "files", "browser", "a", "logout"};

    // Update your loop to use the "win." prefix in the menu model
    for (int i = 0; i < 6; i++) {
        // This tells the menu to look for the action on the Window object
        char *detailed_action = g_strdup_printf("win.%s", actions[i]);
        g_menu_append(menu_model, items[i], detailed_action);
        g_free(detailed_action);

        GSimpleAction *action = g_simple_action_new(actions[i], NULL);
        g_simple_action_set_enabled(action, TRUE);
        g_signal_connect(action, "activate", G_CALLBACK(on_menu_action), window);
        g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(action));
    }

    // --- 3. Create the Menu Button ---
    // In GTK4, GtkMenuButton handles the popover logic for you automatically
    GtkWidget *menu_btn = gtk_menu_button_new();
    gtk_menu_button_set_label(GTK_MENU_BUTTON(menu_btn), "Menu");
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(menu_btn), G_MENU_MODEL(menu_model));
    gtk_menu_button_set_direction(GTK_MENU_BUTTON(menu_btn), GTK_ARROW_UP);
    gtk_box_append(GTK_BOX(box), menu_btn);


    // Launch Button
    GtkWidget *button = gtk_button_new_with_label("Launch Konsole");
    g_signal_connect(button, "clicked", G_CALLBACK(on_launch_clicked), (gpointer)"konsole");
    gtk_box_append(GTK_BOX(box), button);

    // CSS Styling
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(provider,
        "button { min-height: 30px; padding: 2px 10px; margin: 2px; }"
        "window { background-color: #222; color: white; }");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    printf("ONE\n");

    gtk_window_present(window);


    char fn[255];
    sprintf(fn, "./test-%d.log", time(NULL));

    fp = fopen(fn, "wb");
    fprintf(fp, "Output Test\n"); fflush(fp);

    // 1. Get the GDK Display
    GdkDisplay *gdk_display = gdk_display_get_default();
    
    // 2. Extract the raw Wayland wl_display
    struct wl_display *wl_disp = gdk_wayland_display_get_wl_display(gdk_display);



    // 5. Roundtrip: This forces Wayland to process the "Global" list 
    // so registry_handle_global actually gets called immediately.
    //wl_display_roundtrip(wl_disp);

    struct wl_registry *registry = wl_display_get_registry(wl_disp);

    // Pass 'this' or a pointer to a struct as the 'data' argument 
    // so the listener can save the manager pointer
    wl_registry_add_listener(registry, &registry_listener, nullptr);

    // You must roundtrip so the compositor sends the global list
    wl_display_roundtrip(wl_disp);

    if (window != nullptr) {
        //return;
    }
    printf("TWO: %p - %d\n", manager, current_serial);

    wl_display_roundtrip(wl_disp);

    auto e = getenv("NOMODESET");

    if (e && strcmp(e, "1") == 0) {
        fprintf(fp, "NOMODESET\n"); fflush(fp);
        fclose(fp);
        return;
    }

    if (manager && modeContext != nullptr) {
        /*
        fprintf(fp, "SETTING MODE\n"); fflush(fp);

        auto* config = zwlr_output_manager_v1_create_configuration(manager, current_serial);
        
        fprintf(fp, "THREE\n"); fflush(fp);
        wl_display_roundtrip(wl_disp);


        HeadInfo head;
        ModeInfo selected_mode;

        // 2. Add the "head" to the config and set the mode
        auto* config_head = zwlr_output_configuration_v1_enable_head(config, head_context.head_proxy);
        fprintf(fp, "ENABLE HEAD: %p - %p\n", config, head_context.head_proxy); fflush(fp);
        zwlr_output_configuration_head_v1_set_mode(config_head, modeContext->mode_proxy);
        fprintf(fp, "SET HEAD: %p\n", modeContext->mode_proxy); fflush(fp);
        
        // 3. Apply it!
        zwlr_output_configuration_v1_apply(config);

        fprintf(fp, "APPLY HEAD\n"); fflush(fp);
        */
    } else {
        fprintf(fp, "NOT SET\n"); fflush(fp);
    }

    fflush(fp);
    fclose(fp);

    printf("PRESENT\n");
    
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("com.plxwm.panel", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
