# Ecosistema de Memoria en C

Sistema avanzado de gestión de memoria con características de mercado, préstamos automáticos y asignación inteligente.

## Características

- ** Árbol jerárquico** de pools de memoria
- ** Sistema de préstamos** con tasas de interés
- ** Mercado de oferta/demanda** de memoria
- ** Redirección automática** de punteros
- ** Crecimiento automático** de pools
- **️ Seguridad integrada** contra overflows

## Uso Rápido

```c
#include "memory_ecosystem.h"

// Crear ecosistema
PoolTreeManager* ecosystem = ecosystem_create(64 * 1024 * 1024, "MiSistema");

// Crear pools especializados
Memo_Pool* network_pool = ecosystem_create_pool(ecosystem, NULL,
                                               16 * 1024 * 1024,
                                               PRIORITY_CRITICAL, "Red");

// Asignar memoria inteligente
DistributedVar* data = ecosystem_alloc_network(ecosystem, 1024 * 1024,
                                              "Buffer crítico");

// El sistema maneja automáticamente:
// - Crecimiento si es necesario
// - Préstamos entre pools
// - Seguridad de escritura

ecosystem_free(data);
ecosystem_destroy(ecosystem);


## **Instrucciones de Uso:**

```bash
# 1. Compilar todo
make

# 2. Ejecutar demostración completa
./ecosystem_demo

# 3. Ver salida esperada:
# DEMOSTRACIÓN DEL ECOSISTEMA DE MEMORIA
# ══════════════════════════════════════════
#
# DEMO: Ecosistema Básico de Memoria
# ═══════════════════════════════════
#
# Ecosistema de memoria creado: Sistema Principal (64.00 MB)
# Pool creado: Pool de Red (ID: 1, 16.00 MB, Prioridad: 100)
# Pool creado: Pool de Archivos (ID: 2, 8.00 MB, Prioridad: 80)
# Pool creado: Pool de Cache (ID: 3, 4.00 MB, Prioridad: 30)
#
# ASIGNANDO MEMORIA:
# Variable asignada: Buffer de red grande (ID: 1, 2048.00 KB en pool Pool de Red)
# Variable asignada: Datos de archivo (ID: 2, 1024.00 KB en pool Pool de Archivos)
# Variable asignada: Cache temporal (ID: 3, 512.00 KB en pool Pool de Cache)
#
# DEMOSTRANDO SISTEMA DE PRÉSTAMOS:
# Préstamo creado: Pool de Archivos → Pool de Cache (256.00 KB, interés: 8.0%)
# Préstamo exitoso - cache_pool ahora tiene más memoria
# Variable asignada: Cache con memoria prestada (ID: 4, 200.00 KB en pool Pool de Cache)
# Préstamo pagado: Pool de Cache → Pool de Archivos (100.00 KB + interés)
# Préstamo parcialmente pagado
# Variable liberada: Cache con memoria prestada (ID: 4)
# Préstamo pagado: Pool de Cache → Pool de Archivos (156.00 KB + interés)
# Préstamo completamente pagado
#
# ESTADÍSTICAS FINALES:
#
# ESTADÍSTICAS DEL ECOSISTEMA
# ═══════════════════════════════════
# Memoria total:     92.00 MB
# Memoria usada:     3.50 MB
# Oferta disponible: 88.50 MB
# Demanda actual:    0.00 MB
# Valor de mercado:  1.000
# Préstamos totales: 1
# Monto prestado:    0.25 MB
# Crecimientos:      0
# Reducciones:       0
# ═══════════════════════════════════
#
# LIMPIANDO:
# Variable liberada: Buffer de red grande (ID: 1)
# Variable liberada: Datos de archivo (ID: 2)
# Variable liberada: Cache temporal (ID: 3)
# Ecosistema destruido (implementación pendiente)
# Demo completada exitosamente!
