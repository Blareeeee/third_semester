package lab3;

import java.util.HashMap;
import java.util.Map;

final class Stock {
    private final Map<Product, Integer> items = new HashMap<>();

    static Map<Product, Integer> checked(Map<Product, Integer> request) {
        var copy = Map.copyOf(request);
        if (copy.isEmpty() || copy.values().stream().anyMatch(n -> n <= 0)) {
            throw new IllegalArgumentException("Нужны товары с положительным количеством");
        }
        return copy;
    }

    void add(Map<Product, Integer> delivery) {
        delivery.forEach((product, n) -> items.merge(product, n, Math::addExact));
    }

    int count(Product product) {
        return items.getOrDefault(product, 0);
    }

    Map<Product, Integer> available(Map<Product, Integer> request) {
        Map<Product, Integer> result = new HashMap<>();
        request.forEach((product, n) -> {
            int amount = Math.min(n, count(product));
            if (amount > 0) result.put(product, amount);
        });
        return Map.copyOf(result);
    }

    void take(Map<Product, Integer> goods) {
        if (!available(goods).equals(goods)) throw new IllegalStateException("Нет товара");
        goods.forEach((product, n) -> items.put(product, count(product) - n));
    }
}
