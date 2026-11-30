package lab2;

public class GamingComputerBuilder extends ComputerBuilder {
    private String cpuModel;
    private int ramSize;
    private int storageSize;
    private String gpuModel;

    public GamingComputerBuilder() {
        super("Игровой компьютер");
        this.cpuModel = "Intel Core i9";
        this.ramSize = 32;
        this.storageSize = 2000;
        this.gpuModel = "RTX 4080";
    }

    public String getCpuModel() {
        return cpuModel;
    }

    public void setCpuModel(String cpuModel) {
        this.cpuModel = cpuModel;
    }

    public int getRamSize() {
        return ramSize;
    }

    public void setRamSize(int ramSize) {
        this.ramSize = ramSize;
    }

    public int getStorageSize() {
        return storageSize;
    }

    public void setStorageSize(int storageSize) {
        this.storageSize = storageSize;
    }

    public String getGpuModel() {
        return gpuModel;
    }

    public void setGpuModel(String gpuModel) {
        this.gpuModel = gpuModel;
    }

    @Override
    public void buildCpu() {
        getComputer().setCpu(cpuModel);
        markStep();
    }

    @Override
    public void buildRam() {
        getComputer().setRamGb(ramSize);
        markStep();
    }

    @Override
    public void buildStorage() {
        getComputer().setStorageGb(storageSize);
        markStep();
    }

    @Override
    public void buildGpu() {
        getComputer().setGpu(gpuModel);
        markStep();
    }
}

