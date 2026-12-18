package lab3;

import java.util.Map;

public final class Supplier {
    private final Stock stock = new Stock();

    public Supplier(Map<Product, Integer> goods) {
        stock.add(Stock.checked(goods));
    }

    public int count(Product product) {
        return stock.count(product);
    }

    Map<Product, Integer> ship(Map<Product, Integer> request) {
        var goods = stock.available(Stock.checked(request));
        stock.take(goods);
        return goods;
    }
}
