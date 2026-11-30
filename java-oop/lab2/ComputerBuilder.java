package lab2;

public abstract class ComputerBuilder {
    private Computer computer;
    private String name;
    private int stepsDone;

    public ComputerBuilder(String name) {
        this.name = name;
        this.computer = new Computer();
        this.stepsDone = 0;
    }

    public Computer getComputer() {
        return computer;
    }

    public void setComputer(Computer computer) {
        this.computer = computer;
    }

    public String getName() {
        return name;
    }

    public void setName(String name) {
        this.name = name;
    }

    public int getStepsDone() {
        return stepsDone;
    }

    public void setStepsDone(int stepsDone) {
        this.stepsDone = stepsDone;
    }

    public void createNewComputer() {
        computer = new Computer();
        stepsDone = 0;
    }

    protected void markStep() {
        stepsDone++;
    }

    public void showProgress() {
        System.out.println(name + ": выполнено шагов - " + stepsDone);
    }

    public abstract void buildCpu();

    public abstract void buildRam();

    public abstract void buildStorage();

    public abstract void buildGpu();
}

