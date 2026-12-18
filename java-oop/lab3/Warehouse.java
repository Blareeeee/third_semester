package lab3;

import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public final class Warehouse {
    private final String name;
    private final Point location;
    private final int opens;
    private final int closes;
    private final DeliveryService service;
    private final Stock stock = new Stock();
    private final List<Worker> workers = new ArrayList<>();

    Warehouse(String name, Point location, int opens, int closes, DeliveryService service) {
        if (opens < 0 || opens > 23 || closes < 1 || closes > 24 || opens >= closes) {
            throw new IllegalArgumentException("Часы склада должны быть в пределах суток");
        }
        this.name = name;
        this.location = location;
        this.opens = opens;
        this.closes = closes;
        this.service = service;
    }

    public String name() { return name; }
    public LocalDateTime now() { return service.now(); }
    public int count(Product product) { return stock.count(product); }

    public boolean isOpen() {
        return now().getHour() >= opens && now().getHour() < closes;
    }

    public Map<Product, Integer> restock(Supplier supplier, Map<Product, Integer> request) {
        if (!isOpen()) throw new IllegalStateException("Склад закрыт");
        var goods = supplier.ship(request);
        stock.add(goods);
        return goods;
    }

    void checkIn(Worker worker) {
        workers.add(worker);
    }

    void finishShifts() {
        workers.forEach(worker -> worker.finishIfDue(now()));
        workers.removeIf(worker -> !worker.onShift());
    }

    Order plan(Customer customer, Map<Product, Integer> request) {
        if (!isOpen()) return null;
        var goods = stock.available(request);
        if (goods.isEmpty()) return null;
        long units = goods.values().stream().mapToLong(Integer::longValue).sum();
        long walk = location.walkTo(customer.address());
        var closing = now().toLocalDate().atStartOfDay().plusHours(closes);
        Order best = null;

        for (Worker worker : workers) {
            if (!(worker instanceof Picker picker)) continue;
            var start = picker.availableAt();
            var ready = start.plusSeconds(picker.packingSeconds(units));
            if (!picker.canWorkUntil(ready)) continue;
            var pickup = ready.plusMinutes(1);
            if (closes - opens != 24 && !pickup.isBefore(closing)) continue;

            for (Worker other : workers) {
                if (!(other instanceof Courier courier)) continue;
                if (courier.availableAt().isAfter(now())) continue;
                var delivery = pickup.plusSeconds(walk + 60);
                var returned = delivery.plusSeconds(walk);
                if (!courier.canWorkUntil(returned)) continue;
                if (best == null || delivery.isBefore(best.delivery())) {
                    best = new Order(customer, this, goods, picker, courier,
                            now(), start, ready, pickup, delivery, returned);
                }
            }
        }
        return best;
    }

    void confirm(Order order) {
        stock.take(order.items());
        order.picker().reserveUntil(order.ready());
        order.courier().reserveUntil(order.returned());
    }
}
