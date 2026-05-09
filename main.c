#include <stdio.h>
#include <stdint.h>
#include <assert.h>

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

int load_page(Page *page, int32_t pagenum);
int save_page(Page *page, int32_t pagenum);

void init_header(Header *header)
{
  header->next_disposed_page = PAGE_USING;
  header->page_count = 1;
  header->first_disposed_page = -1;
  header->first_bucket_page = -1;
}

int init_db()
{
  Page header = {0};
  init_header(&header.header);

  if (!save_page(&header, 0)) return 0;
  return 1;
}

int load_page(Page *page, int32_t pagenum)
{
  char file_path[50];
  snprintf(file_path, sizeof(file_path), "data/%d.page", pagenum);

  FILE *pagefile = fopen(file_path, "rb");

  fread(page, PAGE_SIZE, 1, pagefile);

  fclose(pagefile);

  return 1;
}

int save_page(Page *page, int32_t pagenum)
{
  char file_path[50];
  snprintf(file_path, sizeof(file_path), "data/%d.page", pagenum);

  FILE *pagefile = fopen(file_path, "wb");

  fwrite(page, PAGE_SIZE, 1, pagefile);

  fclose(pagefile);

  return 1;
}

// increase header.page_count by 1
// return newly allocated page's number
int32_t request_new_page()
{
  Page header = {0};
  if (!load_page(&header, 0)) return -1;

  int32_t pagenum = -1;

  if (header.header.first_bucket_page == -1) {
    pagenum = 1;

    Page new_page = {0};
    new_page.bucket = (Bucket){
      .next_disposed_page = PAGE_USING,
      .item_count = 0,
      .prev_page = -1,
      .next_page = -1,
    };

    if (!save_page(&new_page, pagenum)) return -1;
    header.header.page_count++;
  } else if (header.header.first_disposed_page != -1) {
    pagenum = header.header.first_disposed_page;

    Page disposed = {0};
    if (!load_page(&disposed, pagenum)) return -1;

    header.header.first_disposed_page = disposed.bucket.next_disposed_page;
  } else {
    pagenum = header.header.page_count++;
  }
  if (!save_page(&header, 0)) return -1;

  return pagenum;
}

int insert_item(int32_t item)
{
  Page header = {0};
  if (!load_page(&header, 0)) return -1;

  if (header.header.first_bucket_page == -1) {
    int32_t new_pagenum = request_new_page();
    if (!load_page(&header, 0)) return -1;
    header.header.first_bucket_page = new_pagenum;
  }

  Page page = {0};
  int32_t pagenum = header.header.first_bucket_page;
  if (!load_page(&page, header.header.first_bucket_page)) return -1;

  while (page.bucket.next_page != -1) {
    pagenum = page.bucket.next_page;
    if (!load_page(&page, page.bucket.next_page)) return -1;
  }

  if (page.bucket.item_count < 4) {
    page.bucket.items[page.bucket.item_count++] = item;
  } else {
    int32_t new_pagenum = request_new_page();
    if (!load_page(&header, 0)) return -1;
    page.bucket.next_page = new_pagenum;

    Page new_page = {0};
    new_page.bucket.next_disposed_page = PAGE_USING;
    new_page.bucket.next_page = -1;

    page.bucket.next_page = new_pagenum;
    new_page.bucket.prev_page = pagenum;

    new_page.bucket.items[new_page.bucket.item_count++] = item;

    if (!save_page(&new_page, new_pagenum)) return -1;
  }
  if (!save_page(&header, 0)) return -1;
  if (!save_page(&page, pagenum)) return -1;

  return 1;
}

int main()
{
  if(!init_db()) return 1;

  for (int32_t i = 0; i < 13; i++) {
    insert_item(i);
  }

  Page page = {0};
  if (!load_page(&page, 0)) return 1;
  printf("Page(%d)=", 0);
  print_header(&page.header);

  int32_t pagenum = page.header.first_bucket_page;
  if (!load_page(&page, page.header.first_bucket_page)) return 1;

  while (page.bucket.next_page != -1) {
    printf("Page(%d)=", pagenum);
    print_bucket(&page.bucket);

    pagenum = page.bucket.next_page;
    if (!load_page(&page, page.bucket.next_page)) return 1;
  }
  printf("Page(%d)=", pagenum);
  print_bucket(&page.bucket);
  
  return 0;
}

