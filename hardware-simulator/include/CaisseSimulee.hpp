#pragma once

#include <atomic>
#include <mutex>

namespace tvm::hardware {

/**
 * @brief Ressource partagée entre threads de capteurs : le compteur de caisse.
 *
 * Illustration volontaire de deux approches de synchronisation :
 *  - un montant total protégé par mutex (opération composite : lecture+écriture)
 *  - un compteur d'événements en std::atomic (opération simple)
 */
class CaisseSimulee {
public:
    void ajouterMontant(long montant) {
        std::lock_guard<std::mutex> verrou(mutex_);
        totalCollecte_ += montant;
    }

    long totalCollecte() const {
        std::lock_guard<std::mutex> verrou(mutex_);
        return totalCollecte_;
    }

    void incrementerEvenements() {
        nombreEvenements_.fetch_add(1, std::memory_order_relaxed);
    }

    long nombreEvenements() const {
        return nombreEvenements_.load(std::memory_order_relaxed);
    }

private:
    mutable std::mutex mutex_;
    long totalCollecte_ = 0;
    std::atomic<long> nombreEvenements_{0};
};

} // namespace tvm::hardware
