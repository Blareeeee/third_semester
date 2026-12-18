package lab3;

public record Product(String name) {
    public Product {
        if (name == null || name.isBlank()) {
            throw new IllegalArgumentException("Укажите название товара");
        }
    }
}
