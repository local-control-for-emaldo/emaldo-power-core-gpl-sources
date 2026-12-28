// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

static int cmdline_proc_show(struct seq_file *m, void *v)
{
	seq_puts(m, saved_command_line);
	seq_putc(m, '\n');
	return 0;
}

static int version_uboot_proc_show(struct seq_file *m, void *v)
{
	int i;
	int len;
	char * pattern_str = "uboot_version=";
	char * dest_str = strstr(saved_command_line, pattern_str);
	char * version_str = dest_str + strlen(pattern_str);
	char new_version_str[50];
	for (i=0;i<strlen(dest_str);i++)
	{
		if ((char)*(dest_str + i) == ' ')
			len = i;
	}

	strncpy(new_version_str, version_str, strlen(version_str));
	//*(version_str + len - strlen(pattern_str)) = '\0';
	new_version_str[len - strlen(pattern_str)] = '\0';
	if (dest_str)
		seq_puts(m, new_version_str);
	else
		seq_puts(m, "no uboot version");
	seq_putc(m, '\n');
	return 0;
}

static int version_screen_proc_show(struct seq_file *m, void *v)
{
	char * pattern_str = "screen_version=";
	char * dest_str = strstr(saved_command_line, pattern_str);
	char * version_str = dest_str + strlen(pattern_str);
	if (dest_str)
		seq_puts(m, version_str);
	else
		seq_puts(m, "no screen version");
	seq_putc(m, '\n');
	return 0;
}

static int __init proc_cmdline_init(void)
{
	proc_create_single("cmdline", 0, NULL, cmdline_proc_show);
	proc_create_single("version_uboot", 0, NULL, version_uboot_proc_show);
	proc_create_single("version_screen", 0, NULL, version_screen_proc_show);
	return 0;
}
fs_initcall(proc_cmdline_init);
