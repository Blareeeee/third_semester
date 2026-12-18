package lab3;

import java.time.LocalDateTime;
import java.util.Map;
import java.util.Random;

public class DeliveryTest {
    private static final Product MILK = new Product("Молоко");
    private static final Product TEA = new Product("Чай");
    private static final LocalDateTime START = LocalDateTime.of(2026, 12, 18, 9, 0);

    private final DeliveryService service = new DeliveryService(START);
    private final Customer user = service.register("Аня", new Point(13, 14));
    private final Warehouse hub = service.addWarehouse("Склад", new Point(10, 10), 0, 24);
    private final Picker picker = new Picker("Оля");
    private final Courier courier = new Courier("Илья");

    private void prepare() {
        hub.restock(new Supplier(Map.of(MILK, 10)), Map.of(MILK, 10));
        picker.startShift(hub, 1);
        courier.startShift(hub, 1);
    }

    private void supplyAndConsent() {
        var supplier = new Supplier(Map.of(MILK, 2));
        var actual = hub.restock(supplier, Map.of(MILK, 8, TEA, 1));
        assert actual.equals(Map.of(MILK, 2)) && supplier.count(MILK) == 0;
        var basket = Map.of(MILK, 3, TEA, 2);
        assert user.order(basket, goods -> true).isEmpty();
        picker.startShift(hub, 1);
        assert user.order(basket, goods -> true).isEmpty();
        courier.startShift(hub, 1);
        assert user.order(Map.of(TEA, 1), goods -> true).isEmpty();
        var refused = user.order(basket, goods -> {
            assert goods.equals(actual);
            return false;
        });
        assert refused.isEmpty() && hub.count(MILK) == 2;
        var accepted = user.order(basket, goods -> goods.equals(actual)).orElseThrow();
        assert accepted.items().equals(actual) && hub.count(MILK) == 0;
        try {
            accepted.items().clear();
            throw new AssertionError();
        } catch (UnsupportedOperationException expected) {
            assert accepted.items().size() == 1;
        }
    }

    private void timeline() {
        prepare();
        var first = user.order(Map.of(MILK, 2), goods -> false).orElseThrow();
        assert first.status() == Order.Status.PACKING;
        assert first.ready().equals(START.plusSeconds(90));
        assert first.pickup().equals(START.plusSeconds(150));
        assert first.delivery().equals(START.plusSeconds(360));
        assert first.returned().equals(START.plusSeconds(510));
        service.advance(90);
        assert first.status() == Order.Status.READY;
        service.advance(60);
        assert first.status() == Order.Status.IN_TRANSIT;
        service.advance(210);
        assert first.status() == Order.Status.DELIVERED;
        service.advance(149);
        assert user.order(Map.of(MILK, 1), goods -> true).isEmpty();
        assert hub.count(MILK) == 8;
        service.advance(1);
        assert user.order(Map.of(MILK, 1), goods -> true).isPresent();
    }

    private void shifts() {
        prepare();
        try {
            picker.startShift(hub, 3);
            throw new AssertionError();
        } catch (IllegalStateException expected) {
            assert picker.onShift();
        }
        service.advance(3300);
        assert user.order(Map.of(MILK, 1), goods -> true).isEmpty();
        service.advance(299);
        assert courier.balance() == 0;
        service.advance(1);
        assert courier.balance() == 300 && picker.balance() == 300;
        assert !picker.onShift() && !courier.onShift();
        picker.startShift(hub, 2);
        service.advance(7200);
        assert picker.balance() == 900 && courier.balance() == 300;
        var absent = new Courier("Олег", 1, 500, new Random(7));
        assert !absent.startShift(hub, 2);
        assert !absent.onShift() && absent.balance() == -500;
        service.advance(7200);
        assert absent.balance() == -500;
    }

    private void routing() {
        prepare();
        var near = service.addWarehouse("Рядом", new Point(13, 13), 9, 10);
        near.restock(new Supplier(Map.of(MILK, 12)), Map.of(MILK, 12));
        new Picker("Ира").startShift(near, 2);
        new Courier("Роман").startShift(near, 2);
        new Courier("Маша").startShift(near, 2);
        var first = user.order(Map.of(MILK, 6), goods -> true).orElseThrow();
        assert first.warehouse() == near && first.delivery().equals(START.plusSeconds(420));
        var next = user.order(Map.of(MILK, 1), goods -> true).orElseThrow();
        assert next.warehouse() == hub;
        assert hub.count(MILK) == 9 && near.count(MILK) == 6;
        service.advance(3600);
        assert !near.isOpen() && hub.isOpen();
        assert user.order(Map.of(MILK, 1), goods -> true).isEmpty();
    }

    private void boundaries() {
        var early = service.addWarehouse("Утро", new Point(1, 1), 9, 10);
        early.restock(new Supplier(Map.of(MILK, 20)), Map.of(MILK, 20));
        new Picker("Ира").startShift(early, 2);
        new Courier("Ян").startShift(early, 2);
        service.advance(3500);
        assert user.order(Map.of(MILK, 1), goods -> true).isEmpty();
        assert early.count(MILK) == 20;
        assert new Point(1, 1).walkTo(new Point(2, 2)) == 42;
        try {
            new Point(101, 2);
            throw new AssertionError();
        } catch (IllegalArgumentException expected) {
            assert new Point(1, 100).x() == 1;
        }
    }

    private void queue() {
        prepare();
        new Courier("Даша").startShift(hub, 1);
        var first = user.order(Map.of(MILK, 2), goods -> true).orElseThrow();
        var next = user.order(Map.of(MILK, 1), goods -> true).orElseThrow();
        assert next.status() == Order.Status.QUEUED;
        assert next.start().equals(first.ready()) && next.courier() != first.courier();
        assert next.delivery().equals(START.plusSeconds(405));
        service.advance(90);
        assert next.status() == Order.Status.PACKING;
    }

    private void shortShift() {
        hub.restock(new Supplier(Map.of(MILK, 10)), Map.of(MILK, 10));
        picker.startShift(hub, 1);
        courier.startShift(hub, 2);
        service.advance(3555);
        assert user.order(Map.of(MILK, 2), goods -> true).isEmpty();
        assert hub.count(MILK) == 10;
        var order = user.order(Map.of(MILK, 1), goods -> true).orElseThrow();
        service.advance(45);
        assert !picker.onShift() && order.status() == Order.Status.READY;
        assert courier.onShift();
    }

    private void midnight() {
        service.advance(14 * 3600 + 3590);
        prepare();
        var order = user.order(Map.of(MILK, 1), goods -> true).orElseThrow();
        assert order.ready().equals(START.plusDays(1).withHour(0).plusSeconds(35));
        service.advance(3600);
        assert picker.balance() == 300 && courier.balance() == 300;
        assert order.status() == Order.Status.DELIVERED;
    }

    public static void main(String[] args) {
        if (!DeliveryTest.class.desiredAssertionStatus()) {
            throw new IllegalStateException("Запустите тест с -ea");
        }
        new DeliveryTest().supplyAndConsent();
        new DeliveryTest().timeline();
        new DeliveryTest().shifts();
        new DeliveryTest().routing();
        new DeliveryTest().boundaries();
        new DeliveryTest().queue();
        new DeliveryTest().shortShift();
        new DeliveryTest().midnight();
        System.out.println("Пройдены все 8 групп проверок");
    }
}
