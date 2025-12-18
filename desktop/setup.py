from setuptools import setup, find_packages

setup(
    name="riscv-hpc-monitor",
    version="1.0.0",
    description="RISC-V Hardware Performance Counter Monitor Desktop Application",
    author="RISC-V HPC Monitor Team",
    packages=find_packages(where="src"),
    package_dir={"": "src"},
    install_requires=[
        "pyserial>=3.5",
        "numpy>=1.24.0",
        "matplotlib>=3.7.0",
        "plotly>=5.14.0",
        "pandas>=2.0.0",
        "rich>=13.0.0",
        "pyqt6>=6.4.0",
    ],
    entry_points={
        "console_scripts": [
            "riscv-hpc-monitor=riscv_hpc_monitor.main:main",
        ],
    },
    python_requires=">=3.8",
)
