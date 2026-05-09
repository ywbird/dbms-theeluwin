#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define PAGE_NO_NEXT (-1)
#define PAGE_USING (-2)
#define PAGE_SIZE (32)

typedef struct {
  int32_t next_disposed_page;
  int32_t item_count;
  int32_t prev_page;
  int32_t next_page;
  int32_t items[4];
} Bucket;

typedef struct {
  int32_t next_disposed_page;  // must be -2(PAGE_USING)
  int32_t page_count;          // including disposed pages
  int32_t first_disposed_page; // -1 if none
  int32_t first_bucket_page;   // -1 if none
  int32_t unused[4];
} Header;

typedef union {
  Bucket bucket;
  Header header;
} Page;

void print_header(Header *header)
{
  printf(
    "Header {                  \n"
    "  .next_disposed_page  = %d,  \n"
    "  .page_count          = %d,  \n"
    "  .first_disposed_page = %d,  \n"
    "  .first_page          = %d,  \n"
    "  .unused[4]           = (...)\n"
    "}                             \n",
    header->next_disposed_page,
    header->page_count,
    header->first_disposed_page,
    header->first_bucket_page
  );
}

void print_bucket(Bucket *bucket)
{
  printf(
    "Bucket {               \n"
    "  .next_disposed_page = %d,\n"
    "  .item_count         = %d,\n"
    "  .prev_page          = %d,\n"
    "  .next_page          = %d,\n"
    "  .items[4]           = ",
    bucket->next_disposed_page,
    bucket->item_count,
    bucket->prev_page,
    bucket->next_page
  );
  for (int32_t i = 0; i < bucket->item_count; i++)
    printf("%d:%d%s", i, bucket->items[i], (i+1)==bucket->item_count ? " " : ", ");
  printf("\n}\n");
}

int load_page(Page *page, const char *pagenum)
{
  char file_path[50];
  snprintf(file_path, sizeof(file_path), "data/%s.page", pagenum);

  FILE *pagefile = fopen(file_path, "rb");

  fread(page, PAGE_SIZE, 1, pagefile);

  fclose(pagefile);

  return 1;
}

int main(int argc, char *argv[])
{
  if (argc != 2) {
    printf(
        "%s: inspect page\n"
        "\n"
        "  Usage: %s <PAGE NUMBER>\n",
        argv[0], argv[0]
    );
    return 1;
  }

  Page page = {0};
  if (!load_page(&page, argv[1])) return 1;
  if (strcmp(argv[1], "0") == 0) {
    printf("Page(%s)=", argv[1]);
    print_header(&page.header);
  } else {
    printf("Page(%s)=", argv[1]);
    print_bucket(&page.bucket);
  }

  return 0;
}
