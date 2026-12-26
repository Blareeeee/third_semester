package pizda;

public class Main {

    public static void main(String[] args) {
        ElectricTrain etalon = new ElectricTrain("001", "Siemens", 2020, "Ласточка", "Москва - Тула");
        etalon.addWagon(new Wagon("1", "Siemens", 2020, 100, true));
        etalon.addWagon(new Wagon("2", "Siemens", 2020, 100, true));
        etalon.addWagon(new Wagon("3", "Siemens", 2020, 100, false));

        ElectricTrain firstCopy = etalon.copy();
        firstCopy.setNumber("002");

        ElectricTrain secondCopy = etalon.copy();
        secondCopy.setNumber("003");
        secondCopy.setRoute("Москва - Калуга");
        secondCopy.addWagon(new Wagon("4", "Siemens", 2021, 100, true));

        System.out.print(etalon.describe());
        System.out.print(firstCopy.describe());
        System.out.print(secondCopy.describe());
    }
}