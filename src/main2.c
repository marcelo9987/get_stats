
#include <stdio.h>
#include <string.h>

#include "event.h"
#include "report.h"
#include "reporting/report.h"

/*
 * Defined in your existing event data module.
 */
extern struct event *events[];
extern size_t events_count;

static void print_usage(const char *program)
{
    printf("Usage: %s --group DIMENSION[,DIMENSION...]\n\n",
           program);

    printf("Available dimensions:\n");
    printf("  year\n");
    printf("  series\n");
    printf("  tag\n");
    printf("  country\n");
    printf("  city\n");
    printf("  language\n");

    printf("\nExample:\n");
    printf("  %s --group year,tag,country,city\n", program);
}

int main(int argc, char *argv[])
{
    if (argc != 3 || strcmp(argv[1], "--group") != 0) {
        print_usage(argv[0]);
        return 1;
    }

    ReportConfig config = {0};

    if (report_config_parse(&config, argv[2]) != 0) {
        fprintf(stderr, "Error: invalid grouping configuration.\n");
        print_usage(argv[0]);
        return 1;
    }

    GroupNode *report = report_build(
        (const struct event *const *)events,
        events_count,
        &config
    );

    if (report == NULL) {
        fprintf(stderr, "Error: could not build report.\n");
        report_config_free(&config);
        return 1;
    }

    report_print(report);

    report_free(report);
    report_config_free(&config);

    return 0;
}
