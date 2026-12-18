package lab3;

import java.time.Duration;
import java.time.LocalDateTime;
import java.util.Map;
import java.util.Random;
import java.util.Scanner;

public class Main {
    private static boolean ask(Map<Product, Integer> available) {
        System.out.println("Доступна только часть корзины");
        available.forEach((product, n) -> System.out.println(product.name() + " × " + n));
        System.out.print("Принять неполный заказ? [да/y] ");
        Scanner input = new Scanner(System.in);
        if (!input.hasNextLine()) return false;
        String answer = input.nextLine().trim();
        return answer.equalsIgnoreCase("да") || answer.equalsIgnoreCase("y");
    }

    private static void show(Order order) {
        System.out.println(order.warehouse().now().toLocalTime() + " " + order.status());
    }

    private static void advanceTo(DeliveryService service, LocalDateTime time) {
        service.advance(Duration.between(service.now(), time).toSeconds());
    }

    public static void main(String[] args) {
        var service = new DeliveryService(LocalDateTime.of(2026, 12, 18, 9, 0));
        var milk = new Product("Молоко");
        var bread = new Product("Хлеб");
        var supplier = new Supplier(Map.of(milk, 8, bread, 1));
        var center = service.addWarehouse("Центр", new Point(10, 10), 8, 21);
        var picker = new Picker("Анна");
        var courier = new Courier("Иван");
        var customer = service.register("Ольга", new Point(13, 14));

        System.out.println("Один склад");
        center.restock(supplier, Map.of(milk, 4, bread, 5));
        System.out.println("Хлеба поступило " + center.count(bread));
        picker.startShift(center, 2);
        courier.startShift(center, 2);
        var first = customer.order(Map.of(milk, 1, bread, 1), goods -> true).orElseThrow();
        System.out.println("Собирает " + first.picker().name() + ", везёт " + first.courier().name());
        System.out.println("Ожидаемая доставка " + first.delivery().toLocalTime());
        show(first);
        advanceTo(service, first.ready());
        show(first);
        advanceTo(service, first.pickup());
        show(first);
        advanceTo(service, first.delivery());
        show(first);
        System.out.println("Возвращение " + first.returned().toLocalTime());
        advanceTo(service, first.returned());

        System.out.println("Несколько складов");
        var near = service.addWarehouse("Рядом", new Point(13, 13), 9, 19);
        near.restock(supplier, Map.of(milk, 4));
        new Picker("Егор").startShift(near, 1);
        var absent = new Courier("Олег", 0.8, 500, new Random(42));
        if (!absent.startShift(near, 1)) {
            System.out.println("Неявка, баланс Олега " + absent.balance());
        }
        new Courier("Вера").startShift(near, 1);
        System.out.println("Корзина Ольги — молоко × 2, хлеб × 1");
        var second = customer.order(Map.of(milk, 2, bread, 1), Main::ask);
        second.ifPresentOrElse(order -> System.out.println(
                order.warehouse().name() + ", доставка " + order.delivery().toLocalTime()),
                () -> System.out.println("Заказ не оформлен"));
        second.ifPresent(order -> {
            advanceTo(service, order.delivery());
            show(order);
        });
        advanceTo(service, first.placed().plusHours(2));
        System.out.println("Заработок Ивана " + courier.balance() + " руб.");
        picker.startShift(center, 1);
        System.out.println("Новая смена Анны " + picker.onShift());
    }
}
