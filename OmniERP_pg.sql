-- =============================================================================
-- OmniERP — Pure ERP PostgreSQL Schema (Idempotent)
-- Tablas: Stores, Departments, ItemBrands, ItemGroups, Items, Customers, Sequences
-- (Company, Employees, Roles/Permissions viven en OmniCore_migrations.sql;
--  Floors, Areas, Tables viven en OmniRestaurant_pg.sql;
--  POSNodes, POSShifts, POSOrders, POSInvoices viven en OmniPOS_pg.sql)
-- =============================================================================

CREATE SCHEMA IF NOT EXISTS erp;

CREATE TABLE IF NOT EXISTS erp."SalesDocuments" (
    "Entry"             SERIAL PRIMARY KEY,
    "Code"              VARCHAR(64) NOT NULL UNIQUE,
    "DocType"           VARCHAR(32) NOT NULL DEFAULT 'ORDER',
    "Status"            VARCHAR(32) NOT NULL DEFAULT 'OPEN',
    "StoreCode"         VARCHAR(64) NOT NULL,
    "NodeCode"          VARCHAR(64),
    "CustomerCode"      VARCHAR(64),
    "CustomerTaxId"     VARCHAR(64),
    "BaseDocumentCode"  VARCHAR(64),
    "TableCode"         VARCHAR(64),
    "Folio"             VARCHAR(64),
    "ValidUntil"        TIMESTAMP,
    "Subtotal"          DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "TaxTotal"          DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "DiscountTotal"     DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "GrandTotal"        DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "IsPaid"            BOOLEAN NOT NULL DEFAULT FALSE,
    "PaymentMethodCode" VARCHAR(64),
    "PaymentReference"  VARCHAR(128),
    "CancelReason"      TEXT,
    "CreatedBy"         VARCHAR(64) NOT NULL DEFAULT 'SYSTEM',
    "CreateDate"        TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"     VARCHAR(64),
    "UpdateDate"        TIMESTAMP
);

CREATE TABLE IF NOT EXISTS erp."SalesDocumentLines" (
    "Entry"        SERIAL PRIMARY KEY,
    "DocumentCode" VARCHAR(64) NOT NULL REFERENCES erp."SalesDocuments"("Code") ON DELETE CASCADE,
    "LineNum"      INTEGER NOT NULL,
    "ItemCode"     VARCHAR(64) NOT NULL,
    "ItemName"     VARCHAR(200) NOT NULL,
    "Quantity"     DOUBLE PRECISION NOT NULL DEFAULT 1.0,
    "UnitPrice"    DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "Discount"     DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "TaxRate"      DOUBLE PRECISION NOT NULL DEFAULT 16.0,
    "LineTotal"    DOUBLE PRECISION NOT NULL DEFAULT 0.0,
    "Notes"        TEXT,
    "Status"       VARCHAR(32) NOT NULL DEFAULT 'OPEN'
);

DO $$ BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_type WHERE typname = 'ItemType') THEN
        CREATE TYPE "ItemType" AS ENUM ('STANDARD', 'SERVICE', 'COMBO', 'RAW_MATERIAL');
    END IF;
    IF NOT EXISTS (SELECT 1 FROM pg_type WHERE typname = 'CustomerStatus') THEN
        CREATE TYPE "CustomerStatus" AS ENUM ('ACTIVE', 'INACTIVE', 'BLOCKED');
    END IF;
END $$;

-- -----------------------------------------------------------------------------
-- 1. Organization (Stores, Departments)
-- -----------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS "Stores" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(20) NOT NULL UNIQUE,
    "Name"             VARCHAR(100) NOT NULL UNIQUE,
    "GuestCustomer"    INT,
    "Address"          VARCHAR(200),
    "Address2"         VARCHAR(200),
    "City"             INT,
    "State"            INT,
    "ZipCode"          INT,
    "Country"          INT,
    "TaxID"            VARCHAR(50),
    "Currency"         INT,
    "Phone1"           VARCHAR(50),
    "Phone2"           VARCHAR(50),
    "Email"            VARCHAR(50),
    "CountCustomer"    INT NOT NULL DEFAULT 0,
    "WebSite"          VARCHAR(50),
    "FacebookProfile"  VARCHAR(50),
    "InstagramProfile" VARCHAR(50),
    "XProfile"         VARCHAR(50),
    "LogoFile"         VARCHAR(255),
    "ImagePath"        VARCHAR(500),
    "ReportsPath"      VARCHAR(500),
    "TicketsPath"      VARCHAR(500),
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

CREATE TABLE IF NOT EXISTS "Departments" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(20) NOT NULL UNIQUE,
    "Name"             VARCHAR(100) NOT NULL UNIQUE,
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

-- -----------------------------------------------------------------------------
-- 2. Inventory & Catalog (ItemBrands, ItemGroups, Items)
-- -----------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS "ItemBrands" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(20) NOT NULL UNIQUE,
    "Name"             VARCHAR(100) NOT NULL UNIQUE,
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

CREATE TABLE IF NOT EXISTS "ItemGroups" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(20) NOT NULL UNIQUE,
    "Name"             VARCHAR(100) NOT NULL UNIQUE,
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

CREATE TABLE IF NOT EXISTS "Items" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(50) NOT NULL UNIQUE,
    "Name"             VARCHAR(150) NOT NULL UNIQUE,
    "Description"      VARCHAR(254),
    "Image"            VARCHAR(255),
    "ItemType"         "ItemType" NOT NULL DEFAULT 'STANDARD',
    "PurchaseItem"     BOOLEAN NOT NULL DEFAULT TRUE,
    "SellItem"         BOOLEAN NOT NULL DEFAULT TRUE,
    "InventoryItem"    BOOLEAN NOT NULL DEFAULT TRUE,
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "Price"            NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "TaxRate"          NUMERIC(6, 4) NOT NULL DEFAULT 0.1600,
    "Brand"            INT,
    "Group"            INT,
    "OnHand"           NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "OnOrder"          NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "OnRequest"        NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MinOrder"         NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MinRequest"       NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MinStock"         NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MaxOrder"         NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MaxRequest"       NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "MaxStock"         NUMERIC(19, 4) NOT NULL DEFAULT 0.0000,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

-- -----------------------------------------------------------------------------
-- 3. Customers
-- -----------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS "Customers" (
    "Entry"            SERIAL PRIMARY KEY,
    "Code"             VARCHAR(50) NOT NULL UNIQUE,
    "Name"             VARCHAR(100) NOT NULL UNIQUE,
    "FirstName"        VARCHAR(50) NOT NULL,
    "MiddleName"       VARCHAR(50),
    "LastName"         VARCHAR(50) NOT NULL,
    "SecondLastName"   VARCHAR(50),
    "TaxID"            VARCHAR(50),
    "Email"            VARCHAR(100),
    "Phone"            VARCHAR(50),
    "PaymentTerms"     INT NOT NULL DEFAULT -1,
    "MaxDiscount"      NUMERIC(19, 6) NOT NULL DEFAULT 0.000000 CHECK ("MaxDiscount" >= 0),
    "CreditLimit"      NUMERIC(19, 6) DEFAULT 0.000000,
    "Status"           "CustomerStatus" NOT NULL DEFAULT 'ACTIVE',
    "IsActive"         BOOLEAN NOT NULL DEFAULT TRUE,
    "IsCanceled"       BOOLEAN NOT NULL DEFAULT FALSE,
    "CreatedBy"        VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"       TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"    VARCHAR(50),
    "UpdateDate"       TIMESTAMPTZ
);

-- -----------------------------------------------------------------------------
-- 4. Sequences Table (Business Consecutive Generation)
-- -----------------------------------------------------------------------------
CREATE TABLE IF NOT EXISTS "Sequences" (
    "Entry"                  SERIAL PRIMARY KEY,
    "Code"                   VARCHAR(20) NOT NULL UNIQUE,
    "Name"                   VARCHAR(100) NOT NULL,
    "UserSequence"           INT NOT NULL DEFAULT 1,
    "StoreSequence"          INT NOT NULL DEFAULT 1,
    "CustomerSequence"       INT NOT NULL DEFAULT 1,
    "AreaSequence"           INT NOT NULL DEFAULT 1,
    "FloorSequence"          INT NOT NULL DEFAULT 1,
    "DeparmentSequence"      INT NOT NULL DEFAULT 1,
    "EmployeeSequence"       INT NOT NULL DEFAULT 1,
    "ItemSequence"           INT NOT NULL DEFAULT 1,
    "ItemBrandSequence"      INT NOT NULL DEFAULT 1,
    "ItemGroupSequence"      INT NOT NULL DEFAULT 1,
    "RoleSequence"           INT NOT NULL DEFAULT 1,
    "UserModuleSequence"     INT NOT NULL DEFAULT 1,
    "UserPermissionSequence" INT NOT NULL DEFAULT 1,
    "TableSequence"          INT NOT NULL DEFAULT 1,
    "NodeSequence"           INT NOT NULL DEFAULT 1,
    "CreatedBy"              VARCHAR(50) NOT NULL DEFAULT 'system',
    "CreateDate"             TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    "LastUpdatedBy"          VARCHAR(50),
    "UpdateDate"             TIMESTAMPTZ
);

INSERT INTO "Sequences" (
    "Entry", "Code", "Name", "UserSequence", "StoreSequence", "CustomerSequence",
    "AreaSequence", "FloorSequence", "DeparmentSequence", "EmployeeSequence",
    "ItemSequence", "ItemBrandSequence", "ItemGroupSequence", "RoleSequence",
    "UserModuleSequence", "UserPermissionSequence", "TableSequence", "NodeSequence",
    "CreatedBy", "CreateDate"
) VALUES (
    1, 'SEQ-MASTER', 'Correlativos Maestros ERP', 1, 1, 1,
    1, 1, 1, 1,
    1, 1, 1, 1,
    1, 1, 1, 1,
    'system', CURRENT_TIMESTAMP
) ON CONFLICT ("Entry") DO NOTHING;

-- -----------------------------------------------------------------------------
-- 5. Indexes
-- -----------------------------------------------------------------------------
CREATE INDEX IF NOT EXISTS "IX_Items_Group" ON "Items" ("Group");
CREATE INDEX IF NOT EXISTS "IX_Items_Brand" ON "Items" ("Brand");
CREATE INDEX IF NOT EXISTS "IX_Items_ItemType" ON "Items" ("ItemType");
CREATE INDEX IF NOT EXISTS "IX_Items_IsActive" ON "Items" ("IsActive");
CREATE INDEX IF NOT EXISTS "IX_Items_IsCanceled" ON "Items" ("IsCanceled");

CREATE INDEX IF NOT EXISTS "IX_Customers_Status" ON "Customers" ("Status");
CREATE INDEX IF NOT EXISTS "IX_Customers_IsActive" ON "Customers" ("IsActive");
CREATE INDEX IF NOT EXISTS "IX_Customers_IsCanceled" ON "Customers" ("IsCanceled");
