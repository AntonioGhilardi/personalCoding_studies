// Arquivo: gui.c
#include "gui.h"
#include "uds_server.h" 
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Widgets Globais
GtkWidget *fault_tree_view;
GtkListStore *fault_list_store; 
GtkWidget *engine_speed_entry; 

// Labels de Freeze Frame (Dados Salvos)
GtkWidget *ff_rpm_label;
GtkWidget *ff_load_label;
GtkWidget *ff_temp_label;
GtkWidget *ff_vspeed_label;

// Labels de Live Data (Dados Atuais)
GtkWidget *live_rpm_label;
GtkWidget *live_load_label;
GtkWidget *live_temp_label;
GtkWidget *live_vspeed_label;

// Cache local de falhas
DisplayDTC current_dtcs[DM1_MAX_DTC_COUNT];
int current_dtc_count = 0;

// --- FUNÇÕES AUXILIARES DE GUI ---

static void create_column(GtkWidget *treeview, const gchar *title, int column_id) {
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes(title, renderer, "text", column_id, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
}

// Atualiza a área de Freeze Frame (Dados da Falha Selecionada)
void update_ff_labels(FreezeFrameData ff) {
    char buffer[64];
    sprintf(buffer, "RPM: %u", ff.engine_speed_rpm);
    gtk_label_set_text(GTK_LABEL(ff_rpm_label), buffer);
    
    sprintf(buffer, "Load: %u%%", ff.engine_load_percent);
    gtk_label_set_text(GTK_LABEL(ff_load_label), buffer);
    
    sprintf(buffer, "Temp: %u C", ff.coolant_temp_C);
    gtk_label_set_text(GTK_LABEL(ff_temp_label), buffer);

    sprintf(buffer, "Speed: %u km/h", ff.vehicle_speed_kmh);
    gtk_label_set_text(GTK_LABEL(ff_vspeed_label), buffer);
}

// Atualiza a área de Live Data (Dados Atuais Simulados)
void update_live_labels(uint16_t rpm, uint8_t load, uint16_t temp, uint16_t speed) {
    char buffer[64];
    
    sprintf(buffer, "RPM: %u", rpm);
    gtk_label_set_text(GTK_LABEL(live_rpm_label), buffer);
    
    sprintf(buffer, "Load: %u%%", load);
    gtk_label_set_text(GTK_LABEL(live_load_label), buffer);
    
    sprintf(buffer, "Temp: %u C", temp);
    gtk_label_set_text(GTK_LABEL(live_temp_label), buffer);
    
    sprintf(buffer, "Speed: %u km/h", speed);
    gtk_label_set_text(GTK_LABEL(live_vspeed_label), buffer);
}

void update_fault_display(void) {
    GtkTreeIter iter;
    DisplayDTC *dtcs;
    int count;

    gtk_list_store_clear(fault_list_store);
    get_active_dtcs(&dtcs, &count); // Pega do servidor
    
    current_dtc_count = count;

    for (int i = 0; i < count; i++) {
        current_dtcs[i] = dtcs[i]; 

        gtk_list_store_append(fault_list_store, &iter);
        gtk_list_store_set(fault_list_store, &iter,
                           COL_SPN, dtcs[i].spn,
                           COL_FMI, dtcs[i].fmi,
                           COL_STATUS, (dtcs[i].is_active ? "ACTIVE" : "STORED"),
                           3, i, // Coluna oculta com o índice
                           -1);
    }
}

// --- CALLBACKS ---

void on_fault_row_selected(GtkTreeSelection *selection, gpointer data) {
    GtkTreeModel *model;
    GtkTreeIter iter;
    int index = -1;
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        gtk_tree_model_get(model, &iter, 3, &index, -1); 
    }

    if (index >= 0 && index < current_dtc_count) {
        update_ff_labels(current_dtcs[index].ff_data); // Mostra FF salvo
    } else {
        update_ff_labels((FreezeFrameData){0});
    }
}

void on_set_engine_speed_clicked(GtkWidget *widget, gpointer data) {
    const char *text = gtk_entry_get_text(GTK_ENTRY(engine_speed_entry));
    long rpm = strtol(text, NULL, 10);
    
    if (rpm >= 0 && rpm <= 8031) {
        // SIMULAÇÃO: Calcula Load, Temp e Speed baseado no RPM
        uint8_t sim_load = (uint8_t)fmin(100.0, (double)rpm / 25.0);
        uint16_t sim_temp = (uint16_t)fmin(110.0, 70.0 + ((double)rpm / 300.0));
        uint16_t sim_speed = (uint16_t)((double)rpm / 40.0);

        // 1. Atualiza Servidor (Lógica)
        set_current_data((uint16_t)rpm, sim_load, sim_temp, sim_speed);

        // 2. Atualiza GUI (Visualização Imediata)
        update_live_labels((uint16_t)rpm, sim_load, sim_temp, sim_speed);
    }
}

void on_inject_fault_clicked(GtkWidget *widget, gpointer data) {
    inject_random_fault(); // Servidor captura o FF agora usando os dados atuais
    update_fault_display();
}

void on_clear_faults_clicked(GtkWidget *widget, gpointer data) {
    handle_dm3_clear();
    update_fault_display();
    update_ff_labels((FreezeFrameData){0});
}

// --- CONFIGURAÇÃO DA JANELA ---

void activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "J1939 ECU Simulator");
    gtk_window_set_default_size(GTK_WINDOW(window), 700, 700);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    // --- 1. CONTROLE DE SIMULAÇÃO ---
    GtkWidget *frame_input = gtk_frame_new("Simulation Input");
    gtk_box_pack_start(GTK_BOX(vbox), frame_input, FALSE, FALSE, 5);
    GtkWidget *hbox_input = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(frame_input), hbox_input);
    
    gtk_box_pack_start(GTK_BOX(hbox_input), gtk_label_new("Set Engine RPM:"), FALSE, FALSE, 5);
    engine_speed_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(engine_speed_entry), "800");
    gtk_box_pack_start(GTK_BOX(hbox_input), engine_speed_entry, FALSE, FALSE, 5);
    
    GtkWidget *btn_set = gtk_button_new_with_label("Update Live Data");
    g_signal_connect(btn_set, "clicked", G_CALLBACK(on_set_engine_speed_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_input), btn_set, FALSE, FALSE, 5);

    // --- 2. LIVE DATA DISPLAY (NOVO) ---
    GtkWidget *frame_live = gtk_frame_new("Live Data (Current Values)");
    gtk_box_pack_start(GTK_BOX(vbox), frame_live, FALSE, FALSE, 5);
    GtkWidget *hbox_live = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_container_add(GTK_CONTAINER(frame_live), hbox_live);

    live_rpm_label = gtk_label_new("RPM: 0");
    live_load_label = gtk_label_new("Load: 0%");
    live_temp_label = gtk_label_new("Temp: 0 C");
    live_vspeed_label = gtk_label_new("Speed: 0 km/h");

    gtk_box_pack_start(GTK_BOX(hbox_live), live_rpm_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_live), live_load_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_live), live_temp_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_live), live_vspeed_label, TRUE, TRUE, 0);

    // --- 3. TABELA DE FALHAS ---
    GtkWidget *label_table = gtk_label_new("<b>Active Faults (DM1)</b> - Select a row to view Freeze Frame");
    gtk_label_set_use_markup(GTK_LABEL(label_table), TRUE);
    gtk_box_pack_start(GTK_BOX(vbox), label_table, FALSE, FALSE, 0);

    fault_list_store = gtk_list_store_new(4, G_TYPE_UINT, G_TYPE_UINT, G_TYPE_STRING, G_TYPE_INT);
    fault_tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(fault_list_store));
    
    create_column(fault_tree_view, "SPN", COL_SPN);
    create_column(fault_tree_view, "FMI", COL_FMI);
    create_column(fault_tree_view, "Status", COL_STATUS);
    
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(fault_tree_view));
    g_signal_connect(sel, "changed", G_CALLBACK(on_fault_row_selected), NULL);
    
    gtk_box_pack_start(GTK_BOX(vbox), fault_tree_view, TRUE, TRUE, 5);

    // --- 4. FREEZE FRAME DISPLAY ---
    GtkWidget *frame_ff = gtk_frame_new("Freeze Frame (Saved Data at Fault Moment)");
    gtk_box_pack_start(GTK_BOX(vbox), frame_ff, FALSE, FALSE, 5);
    GtkWidget *hbox_ff = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_container_add(GTK_CONTAINER(frame_ff), hbox_ff);
    
    ff_rpm_label = gtk_label_new("RPM: -");
    ff_load_label = gtk_label_new("Load: -");
    ff_temp_label = gtk_label_new("Temp: -");
    ff_vspeed_label = gtk_label_new("Speed: -");
    
    gtk_box_pack_start(GTK_BOX(hbox_ff), ff_rpm_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ff), ff_load_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ff), ff_temp_label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ff), ff_vspeed_label, TRUE, TRUE, 0);

    // --- 5. BOTÕES DE AÇÃO ---
    GtkWidget *hbox_btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_btns, FALSE, FALSE, 5);
    
    GtkWidget *btn_inject = gtk_button_new_with_label("INJECT FAULT (Capture FF)");
    g_signal_connect(btn_inject, "clicked", G_CALLBACK(on_inject_fault_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_btns), btn_inject, TRUE, TRUE, 5);
    
    GtkWidget *btn_clear = gtk_button_new_with_label("CLEAR ALL (DM3)");
    g_signal_connect(btn_clear, "clicked", G_CALLBACK(on_clear_faults_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_btns), btn_clear, TRUE, TRUE, 5);

    // Inicializa com dados padrão na tela
    update_live_labels(800, 32, 85, 0);

    // Importante: Mostrar tudo!
    gtk_widget_show_all(window);
}

int run_gui(GtkApplication *app, int argc, char **argv) {
    return g_application_run(G_APPLICATION(app), argc, argv);
}