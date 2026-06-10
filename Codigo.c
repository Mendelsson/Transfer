/*
 * Módulo: io_disco
 * Descripción: Lee /sys/block/sda/stat (o vda) y reporta sectores leídos/escritos
 * Autor: [Nombre completo del estudiante]
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Tu Nombre Completo");  // Reemplazar con nombre real
MODULE_DESCRIPTION("Módulo que lee estadísticas de E/S del disco desde sysfs");

static char *disk_name = "sda";  // Por defecto sda, se puede cambiar a vda
module_param(disk_name, charp, 0444);
MODULE_PARM_DESC(disk_name, "Nombre del disco (sda, vda, etc.)");

static int __init io_disco_init(void)
{
    struct file *file;
    char *buf;
    loff_t pos = 0;
    ssize_t ret;
    char path[64];
    unsigned long sectors_read = 0, sectors_written = 0;
    unsigned long read_ios, write_ios, read_merges, write_merges;
    unsigned long read_ticks, write_ticks, in_flight, io_ticks, time_in_queue;

    printk(KERN_INFO "io_disco: Cargando módulo...\n");

    // Construir la ruta del archivo stat
    snprintf(path, sizeof(path), "/sys/block/%s/stat", disk_name);

    // Abrir el archivo
    file = filp_open(path, O_RDONLY, 0);
    if (IS_ERR(file)) {
        printk(KERN_ERR "io_disco: No se pudo abrir %s\n", path);
        return PTR_ERR(file);
    }

    // Asignar buffer
    buf = kmalloc(512, GFP_KERNEL);
    if (!buf) {
        filp_close(file, NULL);
        return -ENOMEM;
    }

    // Leer el archivo usando kernel_read (versión moderna)
    #if LINUX_VERSION_CODE >= KERNEL_VERSION(5,0,0)
        ret = kernel_read(file, buf, 511, &pos);
    #else
        ret = kernel_read(file, pos, buf, 511);
    #endif

    if (ret < 0) {
        printk(KERN_ERR "io_disco: Error al leer %s\n", path);
        kfree(buf);
        filp_close(file, NULL);
        return ret;
    }

    buf[ret] = '\0';

    // Parsear los campos del archivo stat
    // Formato: read_ios read_merges read_sectors read_ticks write_ios write_merges write_sectors write_ticks in_flight io_ticks time_in_queue
    sscanf(buf, "%lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
           &read_ios, &read_merges, &sectors_read, &read_ticks,
           &write_ios, &write_merges, &sectors_written, &write_ticks,
           &in_flight, &io_ticks, &time_in_queue);

    // Reportar con printk
    printk(KERN_INFO "io_disco: Estadísticas de E/S para /dev/%s:\n", disk_name);
    printk(KERN_INFO "io_disco: Sectores leídos desde arranque: %lu\n", sectors_read);
    printk(KERN_INFO "io_disco: Sectores escritos desde arranque: %lu\n", sectors_written);
    printk(KERN_INFO "io_disco: Operaciones de lectura: %lu\n", read_ios);
    printk(KERN_INFO "io_disco: Operaciones de escritura: %lu\n", write_ios);

    // Limpiar
    kfree(buf);
    filp_close(file, NULL);

    return 0;
}

static void __exit io_disco_exit(void)
{
    printk(KERN_INFO "io_disco: Módulo descargado - [Tu Nombre Completo]\n");
}

module_init(io_disco_init);
module_exit(io_disco_exit);
