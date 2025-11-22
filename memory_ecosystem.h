#ifndef MEMORY_ECOSYSTEM_H
#define MEMORY_ECOSYSTEM_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <time.h>

// ======================
// CONSTANTES Y ESTRUCTURAS
// ======================

#define MAX_FRAGMENTS 32
#define LOAN_HISTORY_SIZE 16
#define GROWTH_FACTOR 2
#define SHRINK_THRESHOLD 0.3

typedef enum{
    PRIORITY_CRITICAL    = 100,
    PRIORITY_HIGH        = 80,
    PRIORITY_NORMAL      = 50,
    PRIORITY_LOW         = 30,
    PRIORITY_BACKGROUND  = 10
}MemoryPriority;

typedef enum{
    ALLOC_STRATEGY_CONTIGUOUS,
    ALLOC_STRATEGY_DISTRIBUTED,
    ALLOC_STRATEGY_LOAN
}AllocationStrategy;

// ======================
// DECLARACIONES FORWARD
// ======================

typedef struct Memo_Pool Memo_Pool;
typedef struct MemoryLoan MemoryLoan;
typedef struct DistributedVar DistributedVar;
typedef struct VirtualPointer VirtualPointer;
typedef struct LoanHistoryEntry LoanHistoryEntry;
typedef struct PoolTreeManager PoolTreeManager;

// ======================
// ESTRUCTURAS PRINCIPALES
// ======================

struct LoanHistoryEntry{
    uint32_t loan_id;
    Memo_Pool* partner;
    size_t amount;
    time_t start_time;
    time_t end_time;
    bool completed;
};

struct MemoryLoan{
    uint32_t loan_id;
    time_t timestamp;
    Memo_Pool* lender;
    Memo_Pool* borrower;
    size_t amount;
    double interest_rate;
    MemoryLoan* next;
};

struct Memo_Pool{
    // Identificación y estado
    uint32_t pool_id;
    char name[32];
    MemoryPriority priority;

    // Memoria administrada
    void* memory_block;
    size_t total_size;
    size_t used;
    size_t committed;

    // Mercado de memoria
    size_t available_supply;
    size_t current_demand;
    double market_value;

    // Jerarquía del ecosistema
    Memo_Pool* parent;
    Memo_Pool* first_child;
    Memo_Pool* next_sibling;
    Memo_Pool* preferred_lender;

    // Sistema de préstamos activos
    MemoryLoan* active_loans_given;
    MemoryLoan* active_loans_received;
    size_t total_loaned_out;
    size_t total_borrowed;

    // Historial de transacciones (AHORA DEFINIDO CORRECTAMENTE)
    LoanHistoryEntry loan_history[LOAN_HISTORY_SIZE];
    size_t history_count;

    // Parámetros de mercado
    double base_interest_rate;
    size_t max_loan_amount;
    bool can_lend;
    bool can_borrow;

    // Configuración de crecimiento
    size_t min_size;
    size_t max_size;
    bool auto_grow;
    bool auto_shrink;

    // Seguridad y sincronización
    pthread_mutex_t lock;
    uint32_t checksum;
    size_t allocation_count;
};

struct DistributedVar{
    uint32_t var_id;
    char description[64];

    // Fragmentación
    void* fragments[MAX_FRAGMENTS];
    size_t fragment_sizes[MAX_FRAGMENTS];
    Memo_Pool* fragment_pools[MAX_FRAGMENTS];
    size_t fragment_count;
    size_t total_size;

    // Metadatos de gestión
    void (*destructor)(void*);
    bool auto_clean;
    MemoryPriority priority;

    // Para redirección
    VirtualPointer* virtual_pointers;
    size_t vpointer_count;
};

struct VirtualPointer {
    void** target_pointer;
    DistributedVar* target_var;
    size_t fragment_index;
    Memo_Pool* current_pool;
    VirtualPointer* next;
};

struct PoolTreeManager{
    // Gestión del ecosistema
    Memo_Pool* root_pool;
    size_t total_ecosystem_memory;
    size_t used_ecosystem_memory;
    uint32_t next_pool_id;
    uint32_t next_loan_id;
    uint32_t next_var_id;

    // Mercado global
    double global_market_value;
    size_t total_available_supply;
    size_t total_current_demand;

    // Estrategias
    AllocationStrategy default_strategy;
    bool enable_auto_balancing;

    // Estadísticas
    size_t total_loans_created;
    size_t total_loan_amount;
    size_t auto_grow_count;
    size_t auto_shrink_count;

    // Control
    pthread_mutex_t ecosystem_lock;
    bool shutdown_requested;
};

// ======================
// API DEL ECOSISTEMA
// ======================

// Inicialización
PoolTreeManager* ecosystem_create(size_t initial_size, const char* root_name);
void ecosystem_destroy(PoolTreeManager* manager);

// Gestión de pools
Memo_Pool* ecosystem_create_pool(PoolTreeManager* manager, Memo_Pool* parent,
                                size_t size, MemoryPriority priority,
                                const char* name);
Memo_Pool* ecosystem_find_pool(PoolTreeManager* manager, const char* name);
bool ecosystem_remove_pool(PoolTreeManager* manager, Memo_Pool* pool);

// Asignación de memoria
DistributedVar* ecosystem_alloc(PoolTreeManager* manager, size_t size,
                               MemoryPriority priority, AllocationStrategy strategy,
                               const char* description);
DistributedVar* ecosystem_alloc_network(PoolTreeManager* manager, size_t size,
                                       const char* description);
DistributedVar* ecosystem_alloc_file(PoolTreeManager* manager, size_t size,
                                    const char* description);
void ecosystem_free(DistributedVar* dvar);

// Sistema de préstamos
MemoryLoan* ecosystem_create_loan(Memo_Pool* lender, Memo_Pool* borrower,
                                 size_t amount, double custom_interest);
bool ecosystem_repay_loan(MemoryLoan* loan, size_t amount);
bool ecosystem_force_loan_repayment(Memo_Pool* borrower, Memo_Pool* lender);
size_t ecosystem_calculate_loan_interest(const MemoryLoan* loan);

// Mercado y balanceo
void ecosystem_update_market(PoolTreeManager* manager);
bool ecosystem_balance_memory(PoolTreeManager* manager);
Memo_Pool* ecosystem_find_best_lender(Memo_Pool* borrower, size_t amount);
Memo_Pool* ecosystem_find_best_borrower(Memo_Pool* lender, size_t amount);

// Crecimiento automático
bool ecosystem_auto_grow_pool(Memo_Pool* pool, size_t min_required);
bool ecosystem_auto_shrink_pool(Memo_Pool* pool);
bool ecosystem_create_successor_pool(PoolTreeManager* manager, Memo_Pool* parent,
                                    size_t min_size);

// Redirección de punteros
VirtualPointer* ecosystem_create_vpointer(DistributedVar* dvar, void** target_ptr);
bool ecosystem_redirect_vpointer(VirtualPointer* vptr, void* new_location,
                                Memo_Pool* new_pool);
void ecosystem_destroy_vpointer(VirtualPointer* vptr);

// Utilidades y monitoreo
void ecosystem_print_stats(const PoolTreeManager* manager);
void ecosystem_print_tree(const PoolTreeManager* manager);
void ecosystem_print_market(const PoolTreeManager* manager);
size_t ecosystem_get_available_memory(const Memo_Pool* pool);
double ecosystem_get_pool_utilization(const Memo_Pool* pool);

// Seguridad
bool ecosystem_verify_integrity(const PoolTreeManager* manager);
bool ecosystem_detect_memory_leaks(const PoolTreeManager* manager);

#endif // MEMORY_ECOSYSTEM_H
