package lab3;

import java.time.LocalDateTime;
import java.util.Map;

public record Order(Customer customer, Warehouse warehouse, Map<Product, Integer> items,
                    Picker picker, Courier courier, LocalDateTime placed,
                    LocalDateTime start, LocalDateTime ready, LocalDateTime pickup,
                    LocalDateTime delivery, LocalDateTime returned) {
    public enum Status { QUEUED, PACKING, READY, IN_TRANSIT, DELIVERED }

    public Order {
        items = Map.copyOf(items);
    }

    public Status status() {
        LocalDateTime now = warehouse.now();
        if (now.isBefore(start)) return Status.QUEUED;
        if (now.isBefore(ready)) return Status.PACKING;
        if (now.isBefore(pickup)) return Status.READY;
        if (now.isBefore(delivery)) return Status.IN_TRANSIT;
        return Status.DELIVERED;
    }
}
