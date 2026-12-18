package lab3;

import java.util.Map;
import java.util.Optional;
import java.util.function.Predicate;

public final class Customer {
    private final String name;
    private final Point address;
    private final DeliveryService service;

    Customer(String name, Point address, DeliveryService service) {
        this.name = name;
        this.address = address;
        this.service = service;
    }

    public String name() { return name; }
    public Point address() { return address; }

    public Optional<Order> order(Map<Product, Integer> goods,
                                 Predicate<Map<Product, Integer>> acceptPartial) {
        return service.place(this, Stock.checked(goods), acceptPartial);
    }
}
