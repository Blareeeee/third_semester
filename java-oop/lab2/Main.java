package lab2;

public class Main {
    public static void main(String[] args) {
        ComputerDirector director = new ComputerDirector(new GamingComputerBuilder());
        Computer gaming = director.construct();
        System.out.println("--- Игровой компьютер ---");
        gaming.showSpecs();
        director.getBuilder().showProgress();

        director.setBuilder(new OfficeComputerBuilder());
        Computer office = director.construct();
        System.out.println("--- Офисный компьютер ---");
        office.showSpecs();
        System.out.println("Игровой: " + office.isGaming());

        Computer minimal = director.constructMinimal();
        System.out.println("--- Минимальная сборка ---");
        minimal.showSpecs();

        director.showStatistics();
    }
}
