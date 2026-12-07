-- Core tables, reconstructed from the queries in backend/server.js,
-- frontend/src/pages/SensorReadings.jsx and IotBroker/edge.py.
-- Run this first, then auction_schema.sql.

create extension if not exists "uuid-ossp";

create table if not exists users (
  id uuid primary key default uuid_generate_v4(),
  first_name text not null,
  email text not null unique,
  password_hash text not null,
  role text default 'buyer' check (role in ('farmer', 'buyer')),
  created_at timestamptz default now()
);

create table if not exists marketplace_listings (
  id uuid primary key default uuid_generate_v4(),
  farmer_id uuid not null references users(id) on delete cascade,
  farmer_name text,
  crop_name text not null,
  price_per_unit numeric(12,2) not null,
  quantity integer not null,
  unit text not null,
  description text,
  status text default 'available',
  created_at timestamptz default now()
);

create table if not exists marketplace_transactions (
  id uuid primary key default uuid_generate_v4(),
  listing_id uuid references marketplace_listings(id) on delete set null,
  buyer_id uuid not null references users(id) on delete cascade,
  buyer_name text,
  buyer_email text,
  crop_name text,
  farmer_name text,
  farmer_id uuid,
  quantity integer not null,
  unit text,
  price_per_unit numeric(12,2),
  total_price numeric(14,2),
  status text default 'completed',
  created_at timestamptz default now()
);

create table if not exists telemetry (
  id bigint generated always as identity primary key,
  nodeid text,
  temp real,
  hum real,
  soil real,
  raw real,
  motor text,
  created_at timestamptz default now()
);

create table if not exists geofencesnew (
  id bigint generated always as identity primary key,
  polygon jsonb not null,
  metadata jsonb,
  created_at timestamptz default now()
);

create table if not exists bootstrap_tokens (
  token text primary key,
  hw_id text not null unique,
  device_type text not null default 'sensor' check (device_type in ('sensor', 'gps')),
  is_used boolean default false,
  expires_at timestamptz not null
);

create table if not exists devices (
  device_id text primary key,
  hw_id text not null unique,
  public_key text not null,
  device_type text,
  created_at timestamptz default now()
);

create table if not exists user_devices (
  user_id uuid not null references users(id) on delete cascade,
  hw_id text not null,
  device_type text,
  linked_at timestamptz default now(),
  primary key (user_id, hw_id)
);
