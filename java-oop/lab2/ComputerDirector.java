package lab2;

public class ComputerDirector {
    private ComputerBuilder builder;
    private int builtCount;
    private String lastName;

    public ComputerDirector(ComputerBuilder builder) {
        this.builder = builder;
        this.builtCount = 0;
        this.lastName = "нет";
    }

    public ComputerBuilder getBuilder() {
        return builder;
    }

    public void setBuilder(ComputerBuilder builder) {
        this.builder = builder;
    }

    public int getBuiltCount() {
        return builtCount;
    }

    public void setBuiltCount(int builtCount) {
        this.builtCount = builtCount;
    }

    public String getLastName() {
        return lastName;
    }

    public void setLastName(String lastName) {
        this.lastName = lastName;
    }


    public Computer construct() {
        builder.createNewComputer();
        builder.buildCpu();
        builder.buildRam();
        builder.buildStorage();
        builder.buildGpu();
        registerBuild();
        return builder.getComputer();
    }


    public Computer constructMinimal() {
        builder.createNewComputer();
        builder.buildCpu();
        builder.buildRam();
        registerBuild();
        return builder.getComputer();
    }


    public void showStatistics() {
        System.out.println("Собрано компьютеров: " + builtCount);
        System.out.println("Последний собранный: " + lastName);
    }

    private void registerBuild() {
        builtCount++;
        lastName = builder.getName();
    }
}
