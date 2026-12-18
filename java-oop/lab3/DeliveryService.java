package lab3;

import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Predicate;

public final class DeliveryService {
    private final List<Warehouse> warehouses = new ArrayList<>();
    private final List<Customer> customers = new ArrayList<>();
    private LocalDateTime now;

    public DeliveryService(LocalDateTime start) {
        now = Objects.requireNonNull(start);
    }

    public LocalDateTime now() { return now; }

    public void advance(long seconds) {
        if (seconds < 0) throw new IllegalArgumentException("Время идёт только вперёд");
        now = now.plusSeconds(seconds);
        warehouses.forEach(Warehouse::finishShifts);
    }

    public Warehouse addWarehouse(String name, Point location, int opens, int closes) {
        if (name == null || name.isBlank()) throw new IllegalArgumentException("Укажите склад");
        var warehouse = new Warehouse(name, Objects.requireNonNull(location), opens, closes, this);
        warehouses.add(warehouse);
        return warehouse;
    }

    public Customer register(String name, Point address) {
        if (name == null || name.isBlank()) throw new IllegalArgumentException("Укажите имя");
        var customer = new Customer(name, Objects.requireNonNull(address), this);
        customers.add(customer);
        return customer;
    }

    Optional<Order> place(Customer customer, Map<Product, Integer> request,
                          Predicate<Map<Product, Integer>> acceptPartial) {
        if (!customers.contains(customer)) throw new IllegalArgumentException("Нет регистрации");
        Order best = null;
        for (Warehouse warehouse : warehouses) {
            Order offer = warehouse.plan(customer, request);
            if (offer != null && (best == null || offer.delivery().isBefore(best.delivery()))) {
                best = offer;
            }
        }
        if (best == null) return Optional.empty();

        // Сначала согласие клиента
        if (!best.items().equals(request)) {
            if (!acceptPartial.test(best.items())) return Optional.empty();
            if (!best.equals(best.warehouse().plan(customer, request))) {
                throw new IllegalStateException("Условия изменились, повторите заказ");
            }
        }
        best.warehouse().confirm(best);
        return Optional.of(best);
    }
}
