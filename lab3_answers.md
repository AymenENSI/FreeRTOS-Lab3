# Answers

## Q1

**Question:** Comment empêcher les ISR longues de perturber l'ordonnancement des tâches ?

**Réponse:**

Une ISR longue bloque toutes les tâches et peut causer des dépassements de deadline.

**Solution:** Séparer l'ISR en deux parties :

1. **ISR rapide** : Donne un sémaphore (< 1µs)
2. **Tâche de traitement** : Attend le sémaphore et fait le travail long

**Exemple:**
```c
SemaphoreHandle_t xSem;

void IRAM_ATTR isr_handler(void* arg) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(xSem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void task_handler(void *pv) {
    while(1) {
        xSemaphoreTake(xSem, portMAX_DELAY);
        process_data(); // traitement long ici
    }
}
```

**Avantage:** L'ISR ne bloque plus les tâches, le traitement long peut être préempté.

