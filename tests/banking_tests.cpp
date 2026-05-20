#include <stdexcept>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "Account.h"
#include "Transaction.h"

using ::testing::AtLeast;
using ::testing::InSequence;
using ::testing::Return;

class MockAccount : public Account {
 public:
  MockAccount(int id, int balance) : Account(id, balance) {}

  MOCK_METHOD(int, GetBalance, (), (const, override));
  MOCK_METHOD(void, ChangeBalance, (int diff), (override));
  MOCK_METHOD(void, Lock, (), (override));
  MOCK_METHOD(void, Unlock, (), (override));
};

class TestTransaction : public Transaction {
 public:
  MOCK_METHOD(void, SaveToDataBase, (Account& from, Account& to, int sum), (override));
};

TEST(Account, StoresIdAndInitialBalance) {
  Account account(42, 1000);

  EXPECT_EQ(account.id(), 42);
  EXPECT_EQ(account.GetBalance(), 1000);
}

TEST(Account, ChangesBalanceOnlyWhenLocked) {
  Account account(1, 100);

  EXPECT_THROW(account.ChangeBalance(50), std::runtime_error);

  account.Lock();
  account.ChangeBalance(50);
  account.Unlock();

  EXPECT_EQ(account.GetBalance(), 150);
}

TEST(Account, ThrowsWhenLockedTwice) {
  Account account(1, 100);

  account.Lock();
  EXPECT_THROW(account.Lock(), std::runtime_error);
  account.Unlock();
}

TEST(Transaction, HasDefaultFeeAndAllowsChangingFee) {
  Transaction transaction;

  EXPECT_EQ(transaction.fee(), 1);

  transaction.set_fee(7);

  EXPECT_EQ(transaction.fee(), 7);
}

TEST(Transaction, RejectsSameAccount) {
  Transaction transaction;
  Account account(1, 1000);

  EXPECT_THROW(transaction.Make(account, account, 100), std::logic_error);
}

TEST(Transaction, RejectsNegativeSum) {
  Transaction transaction;
  Account from(1, 1000);
  Account to(2, 100);

  EXPECT_THROW(transaction.Make(from, to, -1), std::invalid_argument);
}

TEST(Transaction, RejectsTooSmallSum) {
  Transaction transaction;
  Account from(1, 1000);
  Account to(2, 100);

  EXPECT_THROW(transaction.Make(from, to, 99), std::logic_error);
}

TEST(Transaction, RejectsFeeThatIsTooLarge) {
  Transaction transaction;
  transaction.set_fee(60);
  Account from(1, 1000);
  Account to(2, 100);

  EXPECT_FALSE(transaction.Make(from, to, 100));
}

TEST(Transaction, ReturnsFalseWhenSourceHasInsufficientBalance) {
  Transaction transaction;
  Account from(1, 100);
  Account to(2, 100);

  EXPECT_FALSE(transaction.Make(from, to, 100));
  EXPECT_EQ(from.GetBalance(), 100);
  EXPECT_EQ(to.GetBalance(), 100);
}

TEST(Transaction, TransfersMoneyAndFeeFromSourceToDestination) {
  Transaction transaction;
  transaction.set_fee(5);
  Account from(1, 1000);
  Account to(2, 100);

  EXPECT_TRUE(transaction.Make(from, to, 100));

  EXPECT_EQ(from.GetBalance(), 895);
  EXPECT_EQ(to.GetBalance(), 200);
}

TEST(Transaction, LocksAccountsAndChangesBalancesInOrder) {
  TestTransaction transaction;
  transaction.set_fee(5);
  MockAccount from(1, 1000);
  MockAccount to(2, 100);

  {
    InSequence sequence;

    EXPECT_CALL(from, Lock());
    EXPECT_CALL(to, Lock());
    EXPECT_CALL(from, GetBalance()).WillOnce(Return(1000));
    EXPECT_CALL(from, ChangeBalance(-105));
    EXPECT_CALL(to, ChangeBalance(100));
    EXPECT_CALL(transaction, SaveToDataBase(testing::Ref(from), testing::Ref(to), 100));
    EXPECT_CALL(to, Unlock());
    EXPECT_CALL(from, Unlock());
  }

  EXPECT_TRUE(transaction.Make(from, to, 100));
}

TEST(Transaction, UnlocksAccountsWhenDebitFails) {
  TestTransaction transaction;
  MockAccount from(1, 100);
  MockAccount to(2, 100);

  EXPECT_CALL(from, Lock());
  EXPECT_CALL(to, Lock());
  EXPECT_CALL(from, GetBalance()).WillOnce(Return(100));
  EXPECT_CALL(from, ChangeBalance).Times(0);
  EXPECT_CALL(to, ChangeBalance).Times(0);
  EXPECT_CALL(transaction, SaveToDataBase).Times(0);
  EXPECT_CALL(to, Unlock()).Times(AtLeast(1));
  EXPECT_CALL(from, Unlock()).Times(AtLeast(1));

  EXPECT_FALSE(transaction.Make(from, to, 100));
}
