package lab3;

import java.time.LocalDateTime;

public abstract sealed class Worker permits Picker, Courier {
    private final String name;
    private Warehouse workplace;
    private LocalDateTime end;
    private LocalDateTime free;
    private int hours;
    private long balance;

    protected Worker(String name) {
        if (name == null || name.isBlank()) throw new IllegalArgumentException("Укажите имя");
        this.name = name;
    }

    protected abstract boolean arrives();

    public final boolean startShift(Warehouse warehouse, int hours) {
        if (workplace != null) throw new IllegalStateException("Смена уже идёт");
        if (hours <= 0 || hours > 24) throw new IllegalArgumentException("Смена от 1 до 24 ч");
        if (!warehouse.isOpen()) throw new IllegalStateException("Склад закрыт");
        if (!arrives()) return false;
        this.hours = hours;
        workplace = warehouse;
        free = warehouse.now();
        end = free.plusHours(hours);
        warehouse.checkIn(this);
        return true;
    }

    final void finishIfDue(LocalDateTime now) {
        if (workplace != null && !now.isBefore(end)) {
            balance += 300L * hours;
            workplace = null;
        }
    }

    final boolean canWorkUntil(LocalDateTime until) {
        return workplace != null && !until.isAfter(end);
    }

    final LocalDateTime availableAt() {
        return free.isAfter(workplace.now()) ? free : workplace.now();
    }

    final void reserveUntil(LocalDateTime time) {
        free = time;
    }

    protected final void fine(int amount) {
        balance -= amount;
    }

    public final boolean onShift() { return workplace != null; }
    public final String name() { return name; }
    public final long balance() { return balance; }
}
