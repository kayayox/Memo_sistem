#include "memory_ecosystem.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

// ======================
// VARIABLE GLOBALE
// ======================

static PoolTreeManager* global_ecosystem = NULL;

// ======================
// FUNCIONES INTERNAS
// ======================

static uint32_t generate_pool_id(PoolTreeManager* manager){
    return manager->next_pool_id++;
}

static uint32_t generate_loan_id(PoolTreeManager* manager){
    return manager->next_loan_id++;
}

static uint32_t generate_var_id(PoolTreeManager* manager){
    return manager->next_var_id++;
}

static size_t calculate_optimal_size(size_t requested, size_t min_size, size_t max_size){
    size_t size = 1;
    while (size < requested && size < max_size){
        size <<= 1;
    }
    return (size < min_size) ? min_size : size;
}

static double calculate_interest_rate(MemoryPriority borrower_prio, MemoryPriority lender_prio){
    double base_rate = 0.05;
    double priority_penalty = (lender_prio - borrower_prio) * 0.01;
    if (priority_penalty < 0) priority_penalty = 0;
    return base_rate + priority_penalty;
}

static void initialize_pool(Memo_Pool* pool, size_t size, MemoryPriority priority, const char* name){
    pool->pool_id = 0;
    strncpy(pool->name, name, 31);
    pool->name[31] = '\0';

    pool->priority = priority;
    pool->memory_block = malloc(size);
    pool->total_size = size;
    pool->used = 0;
    pool->committed = 0;

    pool->available_supply = size;
    pool->current_demand = 0;
    pool->market_value = 1.0;

    pool->parent = NULL;
    pool->first_child = NULL;
    pool->next_sibling = NULL;
    pool->preferred_lender = NULL;

    pool->active_loans_given = NULL;
    pool->active_loans_received = NULL;
    pool->total_loaned_out = 0;
    pool->total_borrowed = 0;

    memset(pool->loan_history, 0, sizeof(pool->loan_history));
    pool->history_count = 0;

    pool->base_interest_rate = 0.05;
    pool->max_loan_amount = size / 2;
    pool->can_lend = (priority <= PRIORITY_NORMAL);
    pool->can_borrow = true;

    pool->min_size = size / 4;
    pool->max_size = size * 8;
    pool->auto_grow = (priority >= PRIORITY_HIGH);
    pool->auto_shrink = true;

    pthread_mutex_init(&pool->lock, NULL);
    pool->checksum = 0;
    pool->allocation_count = 0;
}

static void* pool_alloc_internal(Memo_Pool* pool, size_t size) {
    if (!pool || size == 0 || (pool->used + size) > pool->total_size) {
        return NULL;
    }

    void* ptr = (char*)pool->memory_block + pool->used;
    pool->used += size;
    pool->committed += size;
    pool->available_supply = pool->total_size - pool->used;
    pool->allocation_count++;

    return ptr;
}

static bool pool_free_internal(Memo_Pool* pool, void* ptr, size_t size) {
    if (!pool || !ptr || size == 0) return false;

    pool->used -= size;
    pool->committed -= size;
    pool->available_supply = pool->total_size - pool->used;

    return true;
}

static bool add_loan_to_history(Memo_Pool* pool, const MemoryLoan* loan, bool is_lender) {
    if (pool->history_count >= LOAN_HISTORY_SIZE) {
        memmove(&pool->loan_history[0], &pool->loan_history[1],
                sizeof(LoanHistoryEntry) * (LOAN_HISTORY_SIZE - 1));
        pool->history_count = LOAN_HISTORY_SIZE - 1;
    }

    LoanHistoryEntry* entry = &pool->loan_history[pool->history_count++];
    entry->loan_id = loan->loan_id;
    entry->partner = is_lender ? loan->borrower : loan->lender;
    entry->amount = loan->amount;
    entry->start_time = loan->timestamp;
    entry->end_time = 0;
    entry->completed = false;

    return true;
}

// ======================
// IMPLEMENTACIÓN PÚBLICA
// ======================

PoolTreeManager* ecosystem_create(size_t initial_size, const char* root_name) {
    PoolTreeManager* manager = malloc(sizeof(PoolTreeManager));
    if (!manager) return NULL;

    manager->root_pool = malloc(sizeof(Memo_Pool));
    if (!manager->root_pool) {
        free(manager);
        return NULL;
    }

    size_t optimal_size = calculate_optimal_size(initial_size, 1024, 1024 * 1024 * 1024);
    initialize_pool(manager->root_pool, optimal_size, PRIORITY_NORMAL, root_name);
    manager->root_pool->pool_id = generate_pool_id(manager);

    manager->total_ecosystem_memory = optimal_size;
    manager->used_ecosystem_memory = 0;
    manager->next_pool_id = 1;
    manager->next_loan_id = 1;
    manager->next_var_id = 1;

    manager->global_market_value = 1.0;
    manager->total_available_supply = optimal_size;
    manager->total_current_demand = 0;

    manager->default_strategy = ALLOC_STRATEGY_CONTIGUOUS;
    manager->enable_auto_balancing = true;

    manager->total_loans_created = 0;
    manager->total_loan_amount = 0;
    manager->auto_grow_count = 0;
    manager->auto_shrink_count = 0;

    pthread_mutex_init(&manager->ecosystem_lock, NULL);
    manager->shutdown_requested = false;

    global_ecosystem = manager;
    printf("🌱 Ecosistema de memoria creado: %s (%.2f MB)\n",
           root_name, optimal_size / (1024.0 * 1024.0));

    return manager;
}

Memo_Pool* ecosystem_create_pool(PoolTreeManager* manager, Memo_Pool* parent,
                                size_t size, MemoryPriority priority,
                                const char* name) {
    if (!manager) return NULL;

    pthread_mutex_lock(&manager->ecosystem_lock);

    Memo_Pool* new_pool = malloc(sizeof(Memo_Pool));
    if (!new_pool) {
        pthread_mutex_unlock(&manager->ecosystem_lock);
        return NULL;
    }

    size_t optimal_size = calculate_optimal_size(size, 1024, 256 * 1024 * 1024);
    initialize_pool(new_pool, optimal_size, priority, name);
    new_pool->pool_id = generate_pool_id(manager);

    // Insertar en jerarquía
    if (!parent) parent = manager->root_pool;

    new_pool->parent = parent;
    new_pool->next_sibling = parent->first_child;
    parent->first_child = new_pool;

    // Actualizar estadísticas del ecosistema
    manager->total_ecosystem_memory += optimal_size;
    manager->total_available_supply += optimal_size;

    pthread_mutex_unlock(&manager->ecosystem_lock);

    printf("Pool creado: %s (ID: %u, %.2f MB, Prioridad: %d)\n",
           name, new_pool->pool_id, optimal_size / (1024.0 * 1024.0), priority);

    return new_pool;
}

DistributedVar* ecosystem_alloc(PoolTreeManager* manager, size_t size,
                               MemoryPriority priority, AllocationStrategy strategy,
                               const char* description) {
    if (!manager || size == 0) return NULL;

    DistributedVar* dvar = malloc(sizeof(DistributedVar));
    if (!dvar) return NULL;

    dvar->var_id = generate_var_id(manager);
    strncpy(dvar->description, description, 63);
    dvar->description[63] = '\0';

    dvar->fragment_count = 0;
    dvar->total_size = 0;
    dvar->destructor = NULL;
    dvar->auto_clean = true;
    dvar->priority = priority;
    dvar->virtual_pointers = NULL;
    dvar->vpointer_count = 0;

    // Buscar pool apropiado según prioridad
    Memo_Pool* target_pool = manager->root_pool;
    Memo_Pool* current = manager->root_pool->first_child;

    while (current) {
        if (current->priority >= priority &&
            ecosystem_get_available_memory(current) >= size) {
            target_pool = current;
            break;
        }
        current = current->next_sibling;
    }

    // Intentar asignación
    void* fragment = pool_alloc_internal(target_pool, size);
    if (fragment) {
        dvar->fragments[0] = fragment;
        dvar->fragment_sizes[0] = size;
        dvar->fragment_pools[0] = target_pool;
        dvar->fragment_count = 1;
        dvar->total_size = size;

        manager->used_ecosystem_memory += size;

        printf("Variable asignada: %s (ID: %u, %.2f KB en pool %s)\n",
               description, dvar->var_id, size / 1024.0, target_pool->name);

        return dvar;
    }

    // Si falla, intentar con estrategias alternativas
    if (strategy == ALLOC_STRATEGY_DISTRIBUTED) {
        // TODO: Implementar asignación distribuida
        printf(" Asignación distribuida no implementada aún\n");
    } else if (strategy == ALLOC_STRATEGY_LOAN) {
        // TODO: Implementar asignación con préstamo
        printf(" Asignación con préstamo no implementada aún\n");
    }

    free(dvar);
    return NULL;
}

DistributedVar* ecosystem_alloc_network(PoolTreeManager* manager, size_t size,
                                       const char* description) {
    return ecosystem_alloc(manager, size, PRIORITY_CRITICAL,
                          ALLOC_STRATEGY_CONTIGUOUS, description);
}

DistributedVar* ecosystem_alloc_file(PoolTreeManager* manager, size_t size,
                                    const char* description) {
    return ecosystem_alloc(manager, size, PRIORITY_HIGH,
                          ALLOC_STRATEGY_CONTIGUOUS, description);
}

void ecosystem_free(DistributedVar* dvar) {
    if (!dvar) return;

    // Ejecutar destructor si existe
    if (dvar->destructor) {
        for (size_t i = 0; i < dvar->fragment_count; i++) {
            dvar->destructor(dvar->fragments[i]);
        }
    }

    // Liberar cada fragmento
    for (size_t i = 0; i < dvar->fragment_count; i++) {
        pool_free_internal(dvar->fragment_pools[i], dvar->fragments[i],
                          dvar->fragment_sizes[i]);
    }

    // Liberar virtual pointers
    VirtualPointer* vptr = dvar->virtual_pointers;
    while (vptr) {
        VirtualPointer* next = vptr->next;
        free(vptr);
        vptr = next;
    }

    printf(" Variable liberada: %s (ID: %u)\n", dvar->description, dvar->var_id);
    free(dvar);
}

MemoryLoan* ecosystem_create_loan(Memo_Pool* lender, Memo_Pool* borrower,
                                 size_t amount, double custom_interest) {
    if (!lender || !borrower || amount == 0 || !lender->can_lend || !borrower->can_borrow) {
        return NULL;
    }

    pthread_mutex_lock(&lender->lock);
    pthread_mutex_lock(&borrower->lock);

    // Verificar que el lender tiene suficiente oferta
    if (lender->available_supply < amount) {
        pthread_mutex_unlock(&borrower->lock);
        pthread_mutex_unlock(&lender->lock);
        return NULL;
    }

    MemoryLoan* loan = malloc(sizeof(MemoryLoan));
    if (!loan) {
        pthread_mutex_unlock(&borrower->lock);
        pthread_mutex_unlock(&lender->lock);
        return NULL;
    }

    PoolTreeManager* manager = global_ecosystem;
    if (!manager) {
        free(loan);
        pthread_mutex_unlock(&borrower->lock);
        pthread_mutex_unlock(&lender->lock);
        return NULL;
    }

    loan->loan_id = generate_loan_id(manager);
    loan->timestamp = time(NULL);
    loan->lender = lender;
    loan->borrower = borrower;
    loan->amount = amount;
    loan->interest_rate = (custom_interest > 0) ? custom_interest :
                         calculate_interest_rate(borrower->priority, lender->priority);

    // Actualizar contadores
    lender->available_supply -= amount;
    lender->total_loaned_out += amount;
    borrower->total_borrowed += amount;
    borrower->available_supply += amount;

    // Enlazar préstamos
    loan->next = lender->active_loans_given;
    lender->active_loans_given = loan;

    // También en el borrower (copia simplificada)
    MemoryLoan* borrower_loan = malloc(sizeof(MemoryLoan));
    if (borrower_loan) {
        memcpy(borrower_loan, loan, sizeof(MemoryLoan));
        borrower_loan->next = borrower->active_loans_received;
        borrower->active_loans_received = borrower_loan;
    }

    // Actualizar historial
    add_loan_to_history(lender, loan, true);
    add_loan_to_history(borrower, loan, false);

    // Estadísticas globales
    manager->total_loans_created++;
    manager->total_loan_amount += amount;

    pthread_mutex_unlock(&borrower->lock);
    pthread_mutex_unlock(&lender->lock);

    printf("Préstamo creado: %s → %s (%.2f KB, interés: %.1f%%)\n",
           lender->name, borrower->name, amount / 1024.0, loan->interest_rate * 100);

    return loan;
}

bool ecosystem_repay_loan(MemoryLoan* loan, size_t amount) {
    if (!loan || amount == 0 || amount > loan->amount) return false;

    Memo_Pool* lender = loan->lender;
    Memo_Pool* borrower = loan->borrower;

    pthread_mutex_lock(&lender->lock);
    pthread_mutex_lock(&borrower->lock);

    // Calcular interés si se paga completo
    size_t total_repayment = amount;
    if (amount == loan->amount) {
        total_repayment += (size_t)(loan->amount * loan->interest_rate);
    }

    // Verificar que el borrower puede pagar
    if (borrower->available_supply < total_repayment) {
        pthread_mutex_unlock(&borrower->lock);
        pthread_mutex_unlock(&lender->lock);
        return false;
    }

    // Actualizar contadores
    loan->amount -= amount;
    lender->available_supply += total_repayment;
    lender->total_loaned_out -= amount;
    borrower->available_supply -= total_repayment;
    borrower->total_borrowed -= amount;

    printf("Préstamo pagado: %s → %s (%.2f KB + interés)\n",
           borrower->name, lender->name, amount / 1024.0);

    // Si el préstamo está completamente pagado, eliminarlo
    if (loan->amount == 0) {
        // Eliminar del lender
        MemoryLoan** current = &lender->active_loans_given;
        while (*current) {
            if (*current == loan) {
                *current = loan->next;
                break;
            }
            current = &(*current)->next;
        }

        // Eliminar del borrower (buscar por loan_id)
        MemoryLoan** borrower_current = &borrower->active_loans_received;
        while (*borrower_current) {
            if ((*borrower_current)->loan_id == loan->loan_id) {
                MemoryLoan* to_free = *borrower_current;
                *borrower_current = to_free->next;
                free(to_free);
                break;
            }
            borrower_current = &(*borrower_current)->next;
        }

        // Actualizar historial
        for (size_t i = 0; i < lender->history_count; i++) {
            if (lender->loan_history[i].loan_id == loan->loan_id) {
                lender->loan_history[i].end_time = time(NULL);
                lender->loan_history[i].completed = true;
                break;
            }
        }

        for (size_t i = 0; i < borrower->history_count; i++) {
            if (borrower->loan_history[i].loan_id == loan->loan_id) {
                borrower->loan_history[i].end_time = time(NULL);
                borrower->loan_history[i].completed = true;
                break;
            }
        }

        free(loan);
    }

    pthread_mutex_unlock(&borrower->lock);
    pthread_mutex_unlock(&lender->lock);

    return true;
}

void ecosystem_print_stats(const PoolTreeManager* manager) {
    if (!manager) return;

    printf("\nESTADÍSTICAS DEL ECOSISTEMA\n");
    printf("═══════════════════════════════════\n");
    printf("Memoria total:     %.2f MB\n", manager->total_ecosystem_memory / (1024.0 * 1024.0));
    printf("Memoria usada:     %.2f MB\n", manager->used_ecosystem_memory / (1024.0 * 1024.0));
    printf("Oferta disponible: %.2f MB\n", manager->total_available_supply / (1024.0 * 1024.0));
    printf("Demanda actual:    %.2f MB\n", manager->total_current_demand / (1024.0 * 1024.0));
    printf("Valor de mercado:  %.3f\n", manager->global_market_value);
    printf("Préstamos totales: %zu\n", manager->total_loans_created);
    printf("Monto prestado:    %.2f MB\n", manager->total_loan_amount / (1024.0 * 1024.0));
    printf("Crecimientos:      %zu\n", manager->auto_grow_count);
    printf("Reducciones:       %zu\n", manager->auto_shrink_count);
    printf("═══════════════════════════════════\n");
}

size_t ecosystem_get_available_memory(const Memo_Pool* pool) {
    return pool ? pool->available_supply : 0;
}

// ======================
// FUNCIONES POR IMPLEMENTAR
// ======================

void ecosystem_destroy(PoolTreeManager* manager) {
    if (!manager) return;

    // Implementación básica de destrucción
    if (manager->root_pool) {
        if (manager->root_pool->memory_block) {
            free(manager->root_pool->memory_block);
        }
        pthread_mutex_destroy(&manager->root_pool->lock);
        free(manager->root_pool);
    }

    pthread_mutex_destroy(&manager->ecosystem_lock);
    free(manager);

    if (global_ecosystem == manager) {
        global_ecosystem = NULL;
    }

    printf(" Ecosistema destruido\n");
}

bool ecosystem_auto_grow_pool(Memo_Pool* pool, size_t min_required) {
    if (!pool || min_required == 0) return false;

    printf("Crecimiento automático solicitado para %s (necesita: %zu bytes)\n",
           pool->name, min_required);
    return false;
}

VirtualPointer* ecosystem_create_vpointer(DistributedVar* dvar, void** target_ptr) {
    if (!dvar || !target_ptr) return NULL;

    VirtualPointer* vptr = malloc(sizeof(VirtualPointer));
    if (!vptr) return NULL;

    vptr->target_pointer = target_ptr;
    vptr->target_var = dvar;
    vptr->fragment_index = 0;
    vptr->current_pool = (dvar->fragment_count > 0) ? dvar->fragment_pools[0] : NULL;
    vptr->next = NULL;

    // Enlazar con la variable distribuida
    vptr->next = dvar->virtual_pointers;
    dvar->virtual_pointers = vptr;
    dvar->vpointer_count++;

    printf("Virtual pointer creado para: %s\n", dvar->description);

    return vptr;
}

